# Troubleshooting

### The launcher won't show on the TV
- Is the server running? Open `http://<device-ip>:8777/` in a browser — you should see the launcher.
- Is the TV paired? Rerun `/setup` → Pair. The token lives in `server/token.txt`.
- Is the TV IP correct and reserved? If the TV's IP changed, update it in `/setup`.
- Try the **Relaunch on TV** button on the last setup step, or `POST /api/launch_home`.

### It shows briefly, then SmartCast takes back over
That's expected the first second — the watchdog re-launches within ~1.5–2s. If it *stays* on SmartCast:
- Confirm the watchdog is on (`"watchdog": true` in config, not paused).
- Check the server can reach the TV: `GET /api/current` should return the running app.
- Some SmartCast home variants report differently; open an issue with what `GET /api/current` returns while on the home screen so the home-detection can be widened.

### Pairing fails
- Make sure the TV is **on** and on the same network.
- The PIN expires quickly — start and finish within a minute.
- Wrong port? Most 2018+ models use `7345`. Very old models use `9000` (not yet supported).

### Apps launch the wrong thing
Hosted web apps (Disney+, ESPN, Pluto) carry model/region-specific URLs. Re-capture that app on your own TV via `/setup` → Apps → Capture.

### Weather doesn't show
- `weather_enabled` must be true.
- Auto-location uses `ip-api.com`; if your network blocks it, set a fixed location in config: `"weather": {"lat":39.75,"lon":-84.19,"city":"Dayton"}`.
- The TV's browser needs internet to reach the weather API and fonts.

### It worked, then stopped after a few days (computer)
A login Startup entry only runs at login, so across long uptimes a crashed server never restarts. The Windows installer's **keep-alive task** (every 5 min) fixes this — make sure it exists: `schtasks /Query /TN VizioHomeKeepAlive`. On Pi/Linux, systemd's `Restart=always` handles it.

### ESP32: `launcher.html missing`
You flashed firmware but not the filesystem. Run `pio run -t uploadfs`.

### ESP32: crashes / reboots under load
TLS + web server is memory-tight. Use an **ESP32-S3 with PSRAM**, or reduce mbedTLS buffers via a custom sdkconfig.

### Use normal SmartCast for a while
Pause the watchdog: `http://<device-ip>:8777/api/pause?on=1` (resume with `?on=0`).
