# Choosing your hardware

vizio-home needs one small, always-on device on the same WiFi as the TV. Here's how to choose.

## The options

### Any computer you already leave on — $0
If you have a PC, Mac, or mini-PC that stays awake, just run the Python server on it. Easiest way to try the whole thing before buying anything. Downside: it must stay on and awake (disable sleep), or the launcher stops being served and the watchdog stops bouncing the TV back.

### Raspberry Pi — ~$15 and up (recommended "set and forget")
A **Raspberry Pi Zero 2 W** is the sweet spot: tiny, cheap, WiFi built in, powered over USB. It runs the exact same Python code, installs as a boot service in one command, and tucks behind the TV. Any other Pi (3/4/5) works too. This is the best option for most people who don't want a computer running all day.

### ESP32 — ~$5–10 (cheapest, lowest power)
A microcontroller, not a computer. Runs the dedicated firmware (not Python). Sips power, costs the least, and is small enough to hide anywhere. Recommended board: **ESP32-S3 with PSRAM** for TLS + web-server headroom. Best if you want the absolute cheapest, most power-efficient "plug it in behind the TV" device and don't mind flashing firmware once. See [setup-esp32.md](setup-esp32.md).

## "Can I just use a USB stick in the TV?"

**No — not a storage stick.** SmartCast will not run programs off a USB drive; the USB port is for media playback and power only. There is no way to install vizio-home *onto* the TV.

**But** the TV's USB port supplies 5V power, so you can plug a **USB-powered ESP32 or Pi Zero** into it and tuck the device behind the TV. That's the "plug it in and forget it" setup people usually mean — a tiny computer sipping power from the TV, not software running on the TV.

- Check **Menu → System → Power Mode** (or **USB Power**) on the TV. If "USB Power: Always On" exists, enable it so the device stays powered in standby.
- If USB power cuts off in standby, that's usually fine: when the TV is off there's nothing to relaunch, and the device reboots in seconds when the TV powers on. (The ESP32 reboots fastest; a Pi takes ~20–30s.)

## Quick compare

| | Computer | Raspberry Pi Zero 2 W | ESP32-S3 |
|---|---|---|---|
| Cost | $0 | ~$15 | ~$5–10 |
| Power draw | high | ~1–2 W | ~0.5 W |
| Code | Python | Python (same) | firmware flash |
| Network scan for TV | yes | yes | enter IP |
| Best for | trying it | most people | cheapest/always-on |

## Keep the TV's IP stable

Whatever you choose, give the TV a **static IP or DHCP reservation** in your router so its address doesn't change out from under vizio-home. Find the TV's MAC under **Menu → System → System Information**, then add a reservation in your router's DHCP settings.
