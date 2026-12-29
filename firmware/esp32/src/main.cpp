/*
 * vizio-home ESP32 firmware
 * -------------------------
 * A $5 always-on custom home screen for a Vizio SmartCast TV. Serves the same
 * launcher + setup pages as the Python version and implements the identical
 * /api contract, so the shared web UI works unchanged.
 *
 * Design notes:
 *   - Uses the built-in synchronous WebServer so blocking TLS calls to the TV
 *     happen in loop() context (safe), not in an async callback.
 *   - One TLS connection to the TV at a time via WiFiClientSecure::setInsecure()
 *     (SmartCast uses a self-signed cert on port 7345).
 *   - Config / token / apps persist in LittleFS as JSON.
 *   - If no WiFi is configured or the join fails, it starts a setup hotspot
 *     "vizio-home-setup" and serves the setup page so you can enter WiFi + TV IP.
 *
 * COMMUNITY-TESTED: written to be correct but not yet verified on every board.
 * If you flash it, please open an issue with your board and results.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <ArduinoJson.h>

static const uint16_t HTTP_PORT   = 80;
static const uint16_t TV_API_PORT = 7345;
static const int      WEBVIEW_NS  = 4;
static const char*    WEBVIEW_ID  = "3001";
static const char*    AP_SSID     = "vizio-home-setup";

WebServer server(HTTP_PORT);
String g_pairToken;                 // transient PAIRING_REQ_TOKEN
unsigned long g_lastWatch = 0;
unsigned long g_lastWx = 0;
String g_wxCache;
bool g_apMode = false;

// ----------------------------------------------------------------- storage
String readFile(const char* path) {
  File f = LittleFS.open(path, "r");
  if (!f) return String();
  String s = f.readString();
  f.close();
  return s;
}
bool writeFile(const char* path, const String& body) {
  File f = LittleFS.open(path, "w");
  if (!f) return false;
  f.print(body);
  f.close();
  return true;
}

void loadConfig(JsonDocument& doc) {
  String s = readFile("/config.json");
  if (s.length()) deserializeJson(doc, s);
  if (!doc["tv_name"].is<const char*>()) doc["tv_name"] = "My TV";
  if (!doc["theme"].is<const char*>())   doc["theme"]   = "heatwave";
  if (!doc["grid_columns"].is<int>())     doc["grid_columns"] = 5;
  if (!doc["weather_enabled"].is<bool>()) doc["weather_enabled"] = true;
  if (!doc["watchdog"].is<bool>())        doc["watchdog"] = true;
}
String cfgStr(const char* key) {
  JsonDocument d; loadConfig(d);
  return d[key].is<const char*>() ? String((const char*)d[key]) : String();
}

String launcherUrl() {
  return String("http://") + WiFi.localIP().toString() + "/";
}

// ------------------------------------------------------------- TV TLS call
// Performs a blocking HTTPS request to the TV and returns the response body.
String tvRequest(const char* method, const String& path, const String& jsonBody) {
  String ip = cfgStr("tv_ip");
  if (!ip.length()) return String();

  WiFiClientSecure client;
  client.setInsecure();                 // TV uses a self-signed cert
  client.setTimeout(8000);
  if (!client.connect(ip.c_str(), TV_API_PORT)) return String();

  String token = readFile("/token.txt"); token.trim();
  String req = String(method) + " " + path + " HTTP/1.1\r\n";
  req += "Host: " + ip + "\r\n";
  req += "Content-Type: application/json\r\n";
  if (token.length()) req += "AUTH: " + token + "\r\n";
  req += "Connection: close\r\n";
  req += "Content-Length: " + String(jsonBody.length()) + "\r\n\r\n";
  req += jsonBody;
  client.print(req);

  // Skip headers.
  unsigned long start = millis();
  while (client.connected() && millis() - start < 9000) {
    String line = client.readStringUntil('\n');
    if (line == "\r" || line.length() == 0) break;
  }
  String body;
  while (client.available() || (client.connected() && millis() - start < 9000)) {
    if (client.available()) body += (char)client.read();
    else delay(1);
    if (!client.connected() && !client.available()) break;
  }
  client.stop();
  // Body may be chunked; strip a leading hex chunk-size line if present.
  int nl = body.indexOf('\n');
  if (nl > 0 && body.indexOf('{') > nl) {
    String first = body.substring(0, nl); first.trim();
    bool hexish = first.length() && first.length() < 6;
    for (size_t i = 0; hexish && i < first.length(); i++)
      if (!isxdigit(first[i])) hexish = false;
    if (hexish) body = body.substring(nl + 1);
  }
  int b = body.indexOf('{');
  int e = body.lastIndexOf('}');
  if (b >= 0 && e > b) return body.substring(b, e + 1);
  return body;
}

// --------------------------------------------------------------- pairing
bool pairStart(String& err) {
  String r = tvRequest("PUT", "/pairing/start",
    "{\"DEVICE_ID\":\"vizio-home\",\"DEVICE_NAME\":\"vizio-home\"}");
  JsonDocument d;
  if (deserializeJson(d, r)) { err = "no response"; return false; }
  if (!d["ITEM"]["PAIRING_REQ_TOKEN"].isNull()) {
    g_pairToken = String((long)d["ITEM"]["PAIRING_REQ_TOKEN"]);
    return true;
  }
  err = "no token (TV reachable?)";
  return false;
}
bool pairFinish(const String& pin, String& err) {
  if (!g_pairToken.length()) { err = "start first"; return false; }
  String body = String("{\"DEVICE_ID\":\"vizio-home\",\"CHALLENGE_TYPE\":1,\"RESPONSE_VALUE\":\"")
    + pin + "\",\"PAIRING_REQ_TOKEN\":" + g_pairToken + "}";
  String r = tvRequest("PUT", "/pairing/pair", body);
  JsonDocument d;
  if (deserializeJson(d, r)) { err = "no response"; return false; }
  const char* auth = d["ITEM"]["AUTH_TOKEN"];
  if (auth && strlen(auth)) { writeFile("/token.txt", auth); g_pairToken = ""; return true; }
  err = "wrong PIN?";
  return false;
}

// --------------------------------------------------------- launch / current
String doLaunch(int ns, const String& id, const String& msg) {
  String body = String("{\"VALUE\":{\"MESSAGE\":\"") + msg +
    "\",\"NAME_SPACE\":" + ns + ",\"APP_ID\":\"" + id + "\"}}";
  return tvRequest("PUT", "/app/launch", body);
}
String launchHome() { return doLaunch(WEBVIEW_NS, WEBVIEW_ID, launcherUrl()); }

bool currentApp(int& ns, String& id, String& msg) {
  String r = tvRequest("GET", "/app/current", "");
  JsonDocument d;
  if (deserializeJson(d, r)) return false;
  JsonVariant v = d["ITEM"]["VALUE"];
  if (v.isNull()) return false;
  ns = v["NAME_SPACE"] | -1;
  id = v["APP_ID"].is<const char*>() ? String((const char*)v["APP_ID"]) : String((int)(v["APP_ID"] | 0));
  msg = v["MESSAGE"].is<const char*>() ? String((const char*)v["MESSAGE"]) : String();
  return true;
}

// --------------------------------------------------------------- weather
String getWeather() {
  if (millis() - g_lastWx < 600000UL && g_wxCache.length()) return g_wxCache;
  JsonDocument cfg; loadConfig(cfg);
  if (!(cfg["weather_enabled"] | true)) return "{\"ok\":false}";

  float lat = 0, lon = 0; String city;
  if (cfg["weather"]["lat"].is<float>()) {
    lat = cfg["weather"]["lat"]; lon = cfg["weather"]["lon"];
    city = cfg["weather"]["city"].is<const char*>() ? String((const char*)cfg["weather"]["city"]) : String();
  } else {
    // IP geolocation over plain HTTP (ip-api.com free endpoint).
    WiFiClient http;
    if (http.connect("ip-api.com", 80)) {
      http.print("GET /json/?fields=lat,lon,city HTTP/1.1\r\nHost: ip-api.com\r\nConnection: close\r\n\r\n");
      String resp; unsigned long t = millis();
      while ((http.connected() || http.available()) && millis() - t < 6000) {
        if (http.available()) resp += (char)http.read(); else delay(1);
      }
      http.stop();
      int b = resp.indexOf('{');
      if (b >= 0) {
        JsonDocument g;
        if (!deserializeJson(g, resp.substring(b))) {
          lat = g["lat"] | 0.0f; lon = g["lon"] | 0.0f;
          city = g["city"].is<const char*>() ? String((const char*)g["city"]) : String();
        }
      }
    }
  }

  String out = "{\"ok\":false}";
  WiFiClientSecure c; c.setInsecure(); c.setTimeout(8000);
  if (c.connect("api.open-meteo.com", 443)) {
    String path = String("/v1/forecast?latitude=") + String(lat, 4) +
      "&longitude=" + String(lon, 4) +
      "&current=temperature_2m,weather_code&temperature_unit=fahrenheit";
    c.print(String("GET ") + path + " HTTP/1.1\r\nHost: api.open-meteo.com\r\nConnection: close\r\n\r\n");
    String resp; unsigned long t = millis();
    while ((c.connected() || c.available()) && millis() - t < 8000) {
      if (c.available()) resp += (char)c.read(); else delay(1);
    }
    c.stop();
    int b = resp.indexOf("{\"");
    if (b >= 0) {
      JsonDocument w;
      if (!deserializeJson(w, resp.substring(b))) {
        int code = w["current"]["weather_code"] | 0;
        int temp = (int)round((float)(w["current"]["temperature_2m"] | 0.0f));
        const char* icon = "\xE2\x98\x80"; const char* label = "Clear";
        if (code == 2) { icon = "\xE2\x9B\x85"; label = "Partly cloudy"; }
        else if (code == 3) { icon = "\xE2\x98\x81"; label = "Cloudy"; }
        else if (code >= 45 && code <= 48) { icon = "\xF0\x9F\x8C\xAB"; label = "Fog"; }
        else if (code >= 51 && code <= 67) { icon = "\xF0\x9F\x8C\xA7"; label = "Rain"; }
        else if (code >= 71 && code <= 77) { icon = "\xE2\x9D\x84"; label = "Snow"; }
        else if (code >= 80 && code <= 82) { icon = "\xF0\x9F\x8C\xA6"; label = "Showers"; }
        else if (code >= 95) { icon = "\xE2\x9B\x88"; label = "Storm"; }
        JsonDocument o;
        o["ok"] = true; o["temp"] = temp; o["icon"] = icon; o["label"] = label; o["city"] = city;
        out = ""; serializeJson(o, out);
      }
    }
  }
  g_wxCache = out; g_lastWx = millis();
  return out;
}

// --------------------------------------------------------------- handlers
void sendJson(const String& s) { server.send(200, "application/json", s); }

void handleLauncher() {
  File f = LittleFS.open("/launcher.html", "r");
  if (!f) { server.send(404, "text/plain", "launcher.html missing (run: pio run -t uploadfs)"); return; }
  server.streamFile(f, "text/html"); f.close();
}
void handleSetup() {
  File f = LittleFS.open("/setup.html", "r");
  if (!f) { server.send(404, "text/plain", "setup.html missing (run: pio run -t uploadfs)"); return; }
  server.streamFile(f, "text/html"); f.close();
}
void handleGetConfig() {
  JsonDocument d; loadConfig(d);
  String out; serializeJson(d, out); sendJson(out);
}
void handlePostConfig() {
  String incoming = server.arg("plain");
  JsonDocument cur; loadConfig(cur);
  JsonDocument in;
  if (!deserializeJson(in, incoming))
    for (JsonPair kv : in.as<JsonObject>()) cur[kv.key()] = kv.value();
  String out; serializeJson(cur, out); writeFile("/config.json", out);
  sendJson("{\"ok\":true}");
}
void handleGetApps() {
  String s = readFile("/apps.json");
  if (!s.length()) s = "{\"apps\":[]}";
  // expand SELF -> this device host
  s.replace("SELF", WiFi.localIP().toString());
  sendJson(s);
}
void handlePostApps() {
  writeFile("/apps.json", server.arg("plain"));
  sendJson("{\"ok\":true}");
}
void handleWeather() { sendJson(getWeather()); }
void handleCurrent() {
  int ns; String id, msg;
  if (currentApp(ns, id, msg)) {
    JsonDocument o; o["ok"] = true;
    o["app"]["ns"] = ns; o["app"]["id"] = id; o["app"]["msg"] = msg;
    String out; serializeJson(o, out); sendJson(out);
  } else sendJson("{\"ok\":false}");
}
void handleLaunch() {
  int ns = server.arg("ns").length() ? server.arg("ns").toInt() : 4;
  String id = server.arg("id").length() ? server.arg("id") : String("3001");
  doLaunch(ns, id, server.arg("msg"));
  sendJson("{\"ok\":true}");
}
void handleLaunchHome() { launchHome(); sendJson("{\"ok\":true}"); }
void handlePairStart() {
  String err; bool ok = pairStart(err);
  sendJson(ok ? "{\"ok\":true}" : String("{\"ok\":false,\"error\":\"") + err + "\"}");
}
void handlePairFinish() {
  JsonDocument d; deserializeJson(d, server.arg("plain"));
  String err; bool ok = pairFinish(d["pin"].is<const char*>() ? String((const char*)d["pin"]) : String(), err);
  sendJson(ok ? "{\"ok\":true}" : String("{\"ok\":false,\"error\":\"") + err + "\"}");
}
void handleWifi() {           // POST {ssid,pass} -> save and reboot
  JsonDocument d; deserializeJson(d, server.arg("plain"));
  JsonDocument cfg; loadConfig(cfg);
  cfg["wifi_ssid"] = d["ssid"]; cfg["wifi_pass"] = d["pass"];
  String out; serializeJson(cfg, out); writeFile("/config.json", out);
  sendJson("{\"ok\":true,\"rebooting\":true}");
  delay(500); ESP.restart();
}

void routes() {
  server.on("/", handleLauncher);
  server.on("/index.html", handleLauncher);
  server.on("/setup", handleSetup);
  server.on("/setup.html", handleSetup);
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/config", HTTP_POST, handlePostConfig);
  server.on("/api/apps", HTTP_GET, handleGetApps);
  server.on("/api/apps", HTTP_POST, handlePostApps);
  server.on("/api/weather", handleWeather);
  server.on("/api/current", handleCurrent);
  server.on("/api/launch", handleLaunch);
  server.on("/api/launch_home", HTTP_POST, handleLaunchHome);
  server.on("/api/pair/start", HTTP_POST, handlePairStart);
  server.on("/api/pair/finish", HTTP_POST, handlePairFinish);
  server.on("/api/wifi", HTTP_POST, handleWifi);
  server.on("/api/discover", []() { sendJson("{\"tvs\":[]}"); }); // scan not run on MCU; enter IP
  server.onNotFound([]() { handleLauncher(); });
}

// --------------------------------------------------------------- wifi/setup
void startAP() {
  g_apMode = true;
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID);
  Serial.printf("Setup hotspot '%s' at %s/setup\n", AP_SSID, WiFi.softAPIP().toString().c_str());
}
bool joinWifi() {
  JsonDocument cfg; loadConfig(cfg);
  const char* ssid = cfg["wifi_ssid"];
  const char* pass = cfg["wifi_pass"];
  if (!ssid || !strlen(ssid)) return false;
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass ? pass : "");
  unsigned long t = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t < 20000) delay(250);
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("WiFi OK, http://%s/  (setup at /setup)\n", WiFi.localIP().toString().c_str());
    return true;
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  delay(200);
  if (!LittleFS.begin(true)) Serial.println("LittleFS mount failed");
  if (!joinWifi()) startAP();
  routes();
  server.begin();
}

void loop() {
  server.handleClient();
  // Watchdog: keep the TV on our launcher.
  if (!g_apMode && millis() - g_lastWatch > 2000) {
    g_lastWatch = millis();
    JsonDocument cfg; loadConfig(cfg);
    String token = readFile("/token.txt"); token.trim();
    if ((cfg["watchdog"] | true) && cfgStr("tv_ip").length() && token.length()) {
      int ns; String id, msg;
      if (currentApp(ns, id, msg)) {
        bool onLauncher = (id == WEBVIEW_ID && msg.startsWith(String("http://") + WiFi.localIP().toString()));
        bool onHome = (id == "1") || (msg.indexOf("\"app\":\"home\"") >= 0);
        if (!onLauncher && onHome) launchHome();
      }
    }
  }
}
