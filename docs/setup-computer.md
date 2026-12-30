# Setup on a computer (Windows / macOS / Linux)

## 1. Get the code and run it
Install Python 3.8+ if you don't have it. Then:

```bash
git clone https://github.com/rideascooter/vizio-home
cd vizio-home/server
python kiosk.py
```

You should see:
```
vizio-home running
  launcher : http://192.168.1.x:8777/
  setup    : http://localhost:8777/setup
```

## 2. Configure
Open **http://localhost:8777/setup** and follow the wizard:
1. **Find the TV** — click Scan, or type its IP.
2. **Pair** — click "Show PIN on TV", enter the 4-digit PIN that appears.
3. **Apps** — on the TV remote open an app, click Capture, name it. Repeat.
4. **Look** — pick a theme, accent, weather, grid size.
5. **Done** — it launches on the TV.

## 3. Make it permanent (start on boot)

### Windows
Double-click **`server/install/windows/install.cmd`**. It adds vizio-home to your Startup folder (runs at login) and registers a keep-alive task that restarts it within 5 minutes if it ever stops. No admin needed.

> Note: a login-based Startup entry only fires when you log in. The keep-alive task is what covers long uptimes and crashes — keep both.

### macOS
Create a LaunchAgent (`~/Library/LaunchAgents/com.vizio-home.plist`) that runs `python3 /path/to/server/kiosk.py` with `RunAtLoad` and `KeepAlive` true, then `launchctl load` it.

### Linux desktop
Use the Raspberry Pi instructions — the systemd service is identical: [setup-raspberry-pi.md](setup-raspberry-pi.md).

## 4. Keep it awake
On a laptop/desktop, disable sleep (or at least "sleep when plugged in"), or the server stops serving the launcher when the machine sleeps.

## Changing things later
Reopen `/setup` anytime to change the theme, add/remove apps, or re-pair. To temporarily stop the watchdog (e.g. to use SmartCast normally), visit `http://localhost:8777/api/pause?on=1` (and `?on=0` to resume).
