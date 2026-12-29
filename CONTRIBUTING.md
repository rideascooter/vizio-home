# Contributing to vizio-home

Thanks for helping! The two most valuable contributions are **app descriptors** and **themes** — both are easy and don't require deep code knowledge.

## Add app launch descriptors

SmartCast has no "list installed apps" API, so each app's launch code (`NAME_SPACE`, `APP_ID`, and sometimes a `MESSAGE` URL) has to be captured from a real TV. If you've paired a TV and taught it apps, your captured codes help everyone.

1. In the setup wizard, teach the apps you use (open each on the TV; it captures the code).
2. Open your `server/apps.json` and copy the entries.
3. Add them to [`server/apps.sample.json`](server/apps.sample.json) if they're missing or differ, noting your TV model in the PR.

Descriptors are mostly consistent across models, but some (especially hosted web apps like Disney+, Tubi, ESPN) carry model/region-specific URLs — more data makes the starter list better.

## Add a theme

Themes are self-contained blocks in [`server/web/launcher.html`](server/web/launcher.html) (the `THEMES` object). Copy an existing one, change the colors/fonts/background, give it a key, and add it to the wizard's theme list in `server/web/setup.html`. Keep it readable on a TV from across the room (big type, high contrast, a scrim behind text).

## Code

- **Keep the `/api` contract identical** across the Python server and the ESP32 firmware (see [docs/api.md](docs/api.md)). The launcher and setup pages are shared and talk to both.
- Python server targets **3.8+, standard library only** (no pip deps) so it runs anywhere including a bare Raspberry Pi.
- ESP32 firmware is a PlatformIO/Arduino project; keep memory in mind (one TLS connection at a time).
- No telemetry, ever. Nothing phones home.

## Hardware testing

The ESP32 firmware is community-tested — if you flash it, please open an issue with your board, what worked, and what didn't. Especially helpful: boards without PSRAM, and TLS stability notes.
