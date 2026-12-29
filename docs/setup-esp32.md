# Setup on an ESP32

The cheapest, lowest-power option: ~$5–10, runs dedicated firmware, plugs into the TV's USB port.

> **Recommended board: ESP32-S3 with PSRAM.** TLS to the TV plus a web server needs memory headroom. A plain ESP32-WROOM usually works but has less margin. This firmware is community-tested — please report results.

## 1. Install PlatformIO
Install [PlatformIO](https://platformio.org/) (VS Code extension or `pip install platformio`).

## 2. Flash firmware + web files
```bash
cd firmware/esp32
pio run -e esp32-s3 -t upload      # firmware   (use -e esp32 for a plain WROOM board)
pio run -e esp32-s3 -t uploadfs    # web pages (launcher + setup) to LittleFS
```
Both steps are required. `uploadfs` ships the launcher and setup pages (auto-copied from `server/web/`).

## 3. First boot — join your WiFi
1. The device starts a hotspot named **`vizio-home-setup`**.
2. Join it from a phone/laptop, open **http://192.168.4.1/setup**.
3. Enter your home WiFi SSID + password. It saves and reboots to join your network.

Find its new IP from your router (or the serial monitor: `pio device monitor`).

## 4. Configure
Open **http://<device-ip>/setup** and finish the wizard:
- **TV** — enter the TV's IP (the ESP32 doesn't scan; reserve the TV's IP in your router).
- **Pair** — show PIN on TV, enter it.
- **Apps** — open each app on the TV, Capture, name it.
- **Look** — theme, accent, weather, grid.

## 5. Mount it behind the TV
Plug it into the TV's USB port. Enable **USB Power: Always On** (Menu → System → Power Mode) if available so it stays powered in standby.

## Updating the look later
Reopen `http://<device-ip>/setup`. To change the launcher *design itself*, edit `server/web/launcher.html`, then re-run `pio run -t uploadfs`.

## Troubleshooting
- **`launcher.html missing`** on the TV → you skipped `uploadfs`. Run it.
- **Can't reach the TV / pairing fails** → check the TV IP is right and the TV is on; some boards need PSRAM for stable TLS.
- **Heap crashes** → use an S3/PSRAM board, or reduce mbedTLS buffer sizes via a custom sdkconfig.
