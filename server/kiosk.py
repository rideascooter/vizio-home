#!/usr/bin/env python3
"""
vizio-home kiosk server.

A tiny, dependency-free server that turns any always-on device (PC, Raspberry
Pi, ...) into a custom home screen for a Vizio SmartCast TV. It:

  * serves the launcher web page to the TV,
  * pairs with the TV and relays app launches over the SmartCast API,
  * fetches local weather for the launcher,
  * runs a watchdog that re-launches the launcher whenever the TV falls back
    to the SmartCast home screen.

Standard library only. Python 3.8+. Runs the same on Windows, macOS, Linux.

    python kiosk.py            # then open http://localhost:8777/setup

Config, apps and the pairing token are written next to this file as
config.json / apps.json / token.txt and are git-ignored. Nothing leaves your
network except (optionally) a weather lookup.
"""

import json, os, ssl, socket, threading, time, urllib.request, urllib.parse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
WEB = os.path.join(HERE, "web")
CONFIG_PATH = os.path.join(HERE, "config.json")
APPS_PATH = os.path.join(HERE, "apps.json")
TOKEN_PATH = os.path.join(HERE, "token.txt")
PAUSE_PATH = os.path.join(HERE, "PAUSE")

PORT = int(os.environ.get("VIZIO_HOME_PORT", "8777"))
TV_API_PORT = 7345            # SmartCast local API (older models use 9000)
WEBVIEW_NS = 4                # generic webview namespace
WEBVIEW_ID = "3001"           # generic webview app id (loads an arbitrary URL)
DEVICE_ID = "vizio-home"
DEVICE_NAME = "vizio-home"

_pair_token = None            # transient PAIRING_REQ_TOKEN between start/finish
_weather_cache = {"t": 0, "data": None}
_lock = threading.Lock()


# ---------------------------------------------------------------- persistence
def load_json(path, default):
    try:
        with open(path, "r", encoding="utf-8") as f:
            return json.load(f)
    except Exception:
        return default

def save_json(path, data):
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=2)

def get_config():
    cfg = {
        "tv_ip": "", "tv_name": "My TV", "theme": "heatwave",
        "custom_theme": {}, "weather_enabled": True, "weather": {"location": "auto"},
        "grid_columns": 5, "watchdog": True,
    }
    cfg.update(load_json(CONFIG_PATH, {}))
    return cfg

def get_token():
    try:
        with open(TOKEN_PATH, "r", encoding="utf-8") as f:
            return f.read().strip()
    except Exception:
        return ""

def set_token(tok):
    with open(TOKEN_PATH, "w", encoding="utf-8") as f:
        f.write(tok or "")


# ------------------------------------------------------------------- network
def local_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("8.8.8.8", 80))
        return s.getsockname()[0]
    except Exception:
        return "127.0.0.1"
    finally:
        s.close()

def launcher_url():
    return "http://%s:%d/" % (local_ip(), PORT)

_ctx = ssl._create_unverified_context()

def tv(method, path, body=None, timeout=6):
    """Call the SmartCast API on the configured TV. Returns parsed JSON dict."""
    cfg = get_config()
    ip = cfg.get("tv_ip", "")
    if not ip:
        return {"_error": "no tv_ip configured"}
    url = "https://%s:%d%s" % (ip, TV_API_PORT, path)
    data = json.dumps(body).encode() if body is not None else None
    req = urllib.request.Request(url, data=data, method=method)
    req.add_header("Content-Type", "application/json")
    tok = get_token()
    if tok:
        req.add_header("AUTH", tok)
    try:
        with urllib.request.urlopen(req, context=_ctx, timeout=timeout) as r:
            return json.loads(r.read().decode() or "{}")
    except Exception as e:
        return {"_error": str(e)}


# --------------------------------------------------------------------- pairing
def pair_start():
    global _pair_token
    r = tv("PUT", "/pairing/start",
           {"DEVICE_ID": DEVICE_ID, "DEVICE_NAME": DEVICE_NAME})
    item = (r.get("ITEM") or {})
    tok = item.get("PAIRING_REQ_TOKEN")
    if tok is not None:
        _pair_token = tok
        return {"ok": True}
    return {"ok": False, "error": r.get("_error") or r.get("STATUS", {}).get("RESULT", "no token")}

def pair_finish(pin):
    global _pair_token
    if _pair_token is None:
        return {"ok": False, "error": "call start first"}
    r = tv("PUT", "/pairing/pair",
           {"DEVICE_ID": DEVICE_ID, "CHALLENGE_TYPE": 1,
            "RESPONSE_VALUE": str(pin), "PAIRING_REQ_TOKEN": _pair_token})
    item = (r.get("ITEM") or {})
    auth = item.get("AUTH_TOKEN")
    if auth:
        set_token(auth)
        _pair_token = None
        return {"ok": True}
    return {"ok": False, "error": r.get("_error") or r.get("STATUS", {}).get("RESULT", "pair failed")}


# ------------------------------------------------------------ launch / current
def do_launch(ns, app_id, msg):
    body = {"VALUE": {"MESSAGE": msg or "", "NAME_SPACE": int(ns), "APP_ID": str(app_id)}}
    return tv("PUT", "/app/launch", body)

def launch_home():
    return do_launch(WEBVIEW_NS, WEBVIEW_ID, launcher_url())

def current_app():
    r = tv("GET", "/app/current")
    v = (r.get("ITEM") or {}).get("VALUE")
    if isinstance(v, dict):
        return {"ns": v.get("NAME_SPACE"), "id": str(v.get("APP_ID")), "msg": v.get("MESSAGE") or ""}
    return None

def is_launcher(app):
    return app and str(app.get("id")) == WEBVIEW_ID and str(app.get("msg", "")).startswith("http://%s:" % local_ip())


# --------------------------------------------------------------------- weather
WMO = {0:("\u2600\uFE0F","Clear"),1:("\U0001F324\uFE0F","Mainly clear"),2:("\u26C5","Partly cloudy"),
       3:("\u2601\uFE0F","Cloudy"),45:("\U0001F32B\uFE0F","Fog"),48:("\U0001F32B\uFE0F","Fog"),
       51:("\U0001F327\uFE0F","Drizzle"),53:("\U0001F327\uFE0F","Drizzle"),55:("\U0001F327\uFE0F","Drizzle"),
       61:("\U0001F327\uFE0F","Rain"),63:("\U0001F327\uFE0F","Rain"),65:("\U0001F327\uFE0F","Heavy rain"),
       71:("\u2744\uFE0F","Snow"),73:("\u2744\uFE0F","Snow"),75:("\u2744\uFE0F","Heavy snow"),
       80:("\U0001F326\uFE0F","Showers"),81:("\U0001F326\uFE0F","Showers"),82:("\u26C8\uFE0F","Heavy showers"),
       95:("\u26C8\uFE0F","Thunderstorm"),96:("\u26C8\uFE0F","Thunderstorm"),99:("\u26C8\uFE0F","Thunderstorm")}

def fetch_json(url, timeout=6):
    req = urllib.request.Request(url, headers={"User-Agent": "vizio-home"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return json.loads(r.read().decode())

def get_weather():
    now = time.time()
    if _weather_cache["data"] and now - _weather_cache["t"] < 600:
        return _weather_cache["data"]
    cfg = get_config()
    if not cfg.get("weather_enabled", True):
        return {"ok": False}
    loc = cfg.get("weather", {}).get("location", "auto")
    try:
        if loc == "auto" or not isinstance(loc, dict):
            geo = fetch_json("http://ip-api.com/json/?fields=lat,lon,city")
            lat, lon, city = geo.get("lat"), geo.get("lon"), geo.get("city", "")
        else:
            lat, lon, city = loc.get("lat"), loc.get("lon"), loc.get("city", "")
        w = fetch_json("https://api.open-meteo.com/v1/forecast?latitude=%s&longitude=%s"
                       "&current=temperature_2m,weather_code&temperature_unit=fahrenheit" % (lat, lon))
        cur = w.get("current", {})
        code = int(cur.get("weather_code", 0))
        icon, label = WMO.get(code, ("\u2600\uFE0F", ""))
        data = {"ok": True, "temp": round(cur.get("temperature_2m", 0)),
                "icon": icon, "label": label, "city": city}
    except Exception as e:
        data = {"ok": False, "error": str(e)}
    _weather_cache["t"] = now
    _weather_cache["data"] = data
    return data


# ------------------------------------------------------------------- discovery
def discover(timeout=0.35):
    base = ".".join(local_ip().split(".")[:3])
    found = []
    flock = threading.Lock()
    def probe(n):
        ip = "%s.%d" % (base, n)
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(timeout)
        try:
            if s.connect_ex((ip, TV_API_PORT)) == 0:
                with flock:
                    found.append({"ip": ip, "name": ""})
        except Exception:
            pass
        finally:
            s.close()
    threads = [threading.Thread(target=probe, args=(n,)) for n in range(1, 255)]
    for t in threads: t.start()
    for t in threads: t.join()
    return sorted(found, key=lambda d: int(d["ip"].split(".")[-1]))


# ------------------------------------------------------------- app descriptors
def get_apps():
    apps = load_json(APPS_PATH, {"apps": []})
    if isinstance(apps, list):
        apps = {"apps": apps}
    # expand SELF token in msg urls to this device's URL base
    base = "http://%s:%d" % (local_ip(), PORT)
    for a in apps.get("apps", []):
        if isinstance(a.get("msg"), str) and "SELF" in a["msg"]:
            a["msg"] = a["msg"].replace("SELF", base.split("//")[1])
    return apps


# ----------------------------------------------------------------- watchdog
def watchdog():
    while True:
        time.sleep(1.5)
        try:
            if os.path.exists(PAUSE_PATH):
                continue
            cfg = get_config()
            if not cfg.get("watchdog", True) or not cfg.get("tv_ip") or not get_token():
                continue
            app = current_app()
            if app is None:
                continue
            if is_launcher(app):
                continue
            # Relaunch only when the TV is on the SmartCast home screen.
            if str(app.get("id")) == "1" or str(app.get("msg", "")).find('"app":"home"') >= 0:
                launch_home()
        except Exception:
            pass


# -------------------------------------------------------------------- server
class Handler(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def _send(self, code, body, ctype="application/json"):
        if isinstance(body, (dict, list)):
            body = json.dumps(body).encode()
        elif isinstance(body, str):
            body = body.encode()
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Access-Control-Allow-Origin", "*")
        self.end_headers()
        self.wfile.write(body)

    def _file(self, name, ctype):
        try:
            with open(os.path.join(WEB, name), "rb") as f:
                self._send(200, f.read(), ctype)
        except Exception:
            self._send(404, {"error": "not found"})

    def _body(self):
        n = int(self.headers.get("Content-Length") or 0)
        if not n:
            return {}
        try:
            return json.loads(self.rfile.read(n).decode() or "{}")
        except Exception:
            return {}

    def do_GET(self):
        u = urllib.parse.urlparse(self.path)
        q = urllib.parse.parse_qs(u.query)
        p = u.path
        if p == "/" or p == "/index.html":
            return self._file("launcher.html", "text/html")
        if p == "/setup" or p == "/setup.html":
            return self._file("setup.html", "text/html")
        if p == "/api/config":
            return self._send(200, get_config())
        if p == "/api/apps":
            return self._send(200, get_apps())
        if p == "/api/weather":
            return self._send(200, get_weather())
        if p == "/api/current":
            app = current_app()
            return self._send(200, {"ok": app is not None, "app": app})
        if p == "/api/discover":
            return self._send(200, {"tvs": discover()})
        if p == "/api/launch":
            ns = (q.get("ns") or ["4"])[0]; aid = (q.get("id") or ["3001"])[0]
            msg = (q.get("msg") or [""])[0]
            return self._send(200, {"ok": True, "r": do_launch(ns, aid, msg)})
        if p == "/api/pause":
            on = (q.get("on") or ["1"])[0] == "1"
            if on: open(PAUSE_PATH, "w").close()
            elif os.path.exists(PAUSE_PATH): os.remove(PAUSE_PATH)
            return self._send(200, {"ok": True, "paused": on})
        return self._send(404, {"error": "unknown"})

    def do_POST(self):
        p = urllib.parse.urlparse(self.path).path
        b = self._body()
        if p == "/api/config":
            cfg = get_config(); cfg.update(b); save_json(CONFIG_PATH, cfg)
            return self._send(200, {"ok": True})
        if p == "/api/apps":
            save_json(APPS_PATH, {"apps": b.get("apps", [])})
            return self._send(200, {"ok": True})
        if p == "/api/pair/start":
            return self._send(200, pair_start())
        if p == "/api/pair/finish":
            return self._send(200, pair_finish(b.get("pin")))
        if p == "/api/launch_home":
            return self._send(200, {"ok": True, "r": launch_home()})
        return self._send(404, {"error": "unknown"})


def main():
    threading.Thread(target=watchdog, daemon=True).start()
    srv = ThreadingHTTPServer(("0.0.0.0", PORT), Handler)
    print("vizio-home running")
    print("  launcher : %s" % launcher_url())
    print("  setup    : http://localhost:%d/setup" % PORT)
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
