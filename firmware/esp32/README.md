# vizio-home ESP32 firmware

A $5–10 always-on custom home screen for a Vizio SmartCast TV, running on an ESP32. Plug it into the TV's USB port (or any USB charger) behind the TV and forget it.

## Status

Written to be correct and to match the Python server's behavior exactly, but **not yet hardware-verified on every board**. If you flash it, please open an issue with your board + results. Known-good target: **ESP32-S3 with PSRAM** (TLS to the TV + the web server want the headroom). A plain ESP32-WROOM usually works but has less margin.

## Build & flash (PlatformIO)

```bash
cd firmware/esp32
pio run -e esp32-s3 -t upload      # flash firmware  (use -e esp32 for a plain WROOM)
pio run -e esp32-s3 -t uploadfs    # flash web pages (launcher + setup) to LittleFS
```

The `uploadfs` step ships `data/launcher.html` and `data/setup.html`. The included `prepare_data.py` copies those from `../../server/web/` automatically before each build, so both targets always serve the same UI.

## First-time setup

1. On first boot (no WiFi saved) it creates a WiFi hotspot **`vizio-home-setup`**.
2. Join it from your phone/laptop and open **http://192.168.4.1/setup**.
3. Enter your home WiFi (it reboots and joins), then reopen `http://<device-ip>/setup` and finish: pair with the TV (PIN), add apps, pick a theme.

## Powering it from the TV

Most Vizio USB ports supply 5V. Check **Menu → System → Power Mode / USB Power** — if "USB Power: Always On" is available, enable it so the ESP32 stays powered even in standby. Otherwise a $3 USB wall charger behind the TV works fine (when the TV is off there's nothing to relaunch anyway).

## What's trimmed vs. the computer/Pi version

- **Network scan** for the TV isn't run on the MCU (it's slow and memory-heavy) — enter the TV's IP in setup instead. Reserve the TV's IP in your router so it doesn't change.
- The optional local-app reverse proxy (a PC feature) isn't included — the ESP32 just launches apps and URLs.

## Memory tips

- Keep one TLS connection at a time (the firmware already does).
- If you hit heap issues on a non-PSRAM board, reduce `CONFIG_MBEDTLS_SSL_IN/OUT_CONTENT_LEN` via a custom sdkconfig, or move to an S3/PSRAM board.
