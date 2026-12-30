# vizio-home

**Replace your Vizio SmartCast home screen with a fast, clean, ad-free launcher — powered by a $5 chip, a Raspberry Pi, or any computer on your network.**

Vizio SmartCast TVs can't be rooted or debloated, and they won't run apps off a USB stick. But they *will* load any web page full-screen through their own built-in SmartCast API — and they expose a control API on the local network. `vizio-home` uses both to put a custom home screen on the TV: a grid of just the apps you use, a clock, local weather, and the look you choose. When the TV drifts back to SmartCast's ad-filled home, a small watchdog bounces it right back to yours.

Nothing on the TV is modified, rooted, or voided. Everything runs on a separate device on your WiFi, and it's fully reversible — unplug the device and the TV is exactly as it was.

![The vizio-home launcher — your apps, a clock, and local weather, shown in the Heatwave theme](docs/img/launcher-heatwave.jpg)

---

## How it works (the 30-second version)

1. A tiny always-on device on your network **pairs** with the TV once (a PIN shows on screen).
2. That device **serves a web page** — your custom launcher.
3. It tells the TV, over SmartCast's own API, to **load that page full-screen**.
4. A **watchdog** watches the TV; whenever it lands on the SmartCast home screen, it re-launches your launcher.
5. Tiles on your launcher **relaunch your real apps** (Netflix, YouTube, etc.) through the same API.

The "tiny always-on device" is the only thing you add. Pick whichever fits your home:

| Device | Cost | Best for | Notes |
|---|---|---|---|
| **Any computer** you leave on | $0 | Trying it out | Windows/macOS/Linux. Must stay awake. |
| **Raspberry Pi** (Zero 2 W and up) | ~$15 | Set-and-forget | Runs the same code. Powered by USB behind the TV. |
| **ESP32** (S3 w/ PSRAM recommended) | ~$5–10 | Cheapest, lowest power | Firmware flash. Plugs into the TV's own USB port. |

> **"Can't I just put it on a USB stick in the TV?"** Not a plain storage stick — SmartCast won't run code off USB. But the TV's USB port supplies power, so a **USB-powered ESP32 or Pi** tucked behind the TV *is* the plug-it-in-and-forget-it setup. It's a tiny computer sipping power from the TV, not software on the TV.

---

## Quick start

### On a computer (fastest way to try it)
```bash
# Needs Python 3.8+. No pip packages required.
git clone https://github.com/rideascooter/vizio-home
cd vizio-home/server
python kiosk.py
```
Then open **http://localhost:8777/setup** in a browser and follow the wizard: it finds your TV, pairs with a PIN, lets you pick your apps and a look, and starts the launcher. Full guide: [docs/setup-computer.md](docs/setup-computer.md).

### On a Raspberry Pi
Same as above, plus a one-line installer that runs it as a service and starts it on boot: [docs/setup-raspberry-pi.md](docs/setup-raspberry-pi.md).

### On an ESP32
Flash the firmware with PlatformIO, then connect to its `vizio-home-setup` WiFi hotspot to configure it: [docs/setup-esp32.md](docs/setup-esp32.md).

---

## The setup wizard

You don't edit JSON by hand (unless you want to). The wizard walks you through:

- **Find the TV** — scans your network for SmartCast TVs.
- **Pair** — a PIN appears on the TV; you type it in once.
- **Pick your apps** — open an app on the TV with the remote and the wizard captures how to launch it. (SmartCast has no "list my apps" API, so apps are learned, not listed. A starter list of common ones is included.)
- **Choose a look** — pick a theme (Heatwave, Midnight, Paper, Terminal, Calm) **or build your own** with live color, font, and corner controls; toggle the clock and weather.
- **Done** — it writes your config and launches. Change anything later by reopening the wizard.

![The setup wizard's "Choose the look" step, with theme presets and a Custom option](docs/img/setup-wizard.jpg)

![The built-in custom theme builder — live color, font, and corner controls with an instant preview](docs/img/theme-builder.jpg)

---

## Customize the look

Themes live in [`server/web/launcher.html`](server/web/launcher.html) and are chosen in your config. Ship-in themes:

- **Heatwave** — 80s Memphis / synthwave sunset (the original).
- **Midnight** — clean dark, subtle glow.
- **Paper** — bright, minimal, light.
- **Terminal** — retro green-on-black.
- **Calm** — soft nature gradients.

…and a **Custom** builder in the setup wizard for your own colors, font, and corners.

| Midnight | Paper |
|---|---|
| ![Midnight theme — clean dark with a cool blue clock](docs/img/launcher-midnight.jpg) | ![Paper theme — bright, minimal light mode](docs/img/launcher-paper.jpg) |

Full theming guide (custom colors, fonts, wallpapers): [docs/themes.md](docs/themes.md).

---

## Compatibility

- ✅ **Vizio SmartCast** TVs with the local API on port **7345** (most 2018+ models; older ones use 9000 and are untested).
- ❌ **Not** Samsung (Tizen), LG (webOS), Roku TV, or Amazon Fire TV — different systems entirely.
- For **Android TV / Google TV**, see the original inspiration, [tv-home](https://github.com/mihirgupta0900/tv-home), which debloats over ADB.

---

## Is this safe / allowed?

- It makes **no changes to the TV**. It only uses SmartCast's own pairing + launch API — the same one Vizio's mobile app uses. Unplug the device and the TV is untouched.
- Your pairing token and config stay **on your device**. Nothing is sent anywhere except your TV, a public weather API (optional), and — if you turn it on — your chosen apps' own servers.
- Ad/tracking reduction is done through the TV's **own settings**, not a hack. See [docs/privacy.md](docs/privacy.md).

## Credits & license

Inspired by [tv-home](https://github.com/mihirgupta0900/tv-home) (Android TV) and the Vizio SmartCast API community docs ([exiva](https://github.com/exiva/Vizio_SmartCast_API), [pyvizio](https://github.com/raman325/pyvizio)). MIT licensed — see [LICENSE](LICENSE). Contributions welcome, especially app descriptors for more TVs and new themes: [CONTRIBUTING.md](CONTRIBUTING.md).
