# Apps: how launching works

## Why apps are "learned", not listed
SmartCast has **no API to list installed apps**. The only reliable way to launch an app is to know its launch descriptor:

- `NAME_SPACE` (an integer, e.g. 4 or 5)
- `APP_ID` (a string, e.g. `"1"`, `"669"`)
- sometimes a `MESSAGE` — a URL, for apps that are really hosted web apps (Disney+, ESPN, Pluto, etc.)

So vizio-home **captures** these from your own TV: you open an app with the remote, and the setup wizard reads `GET /app/current` to grab its descriptor.

## Capturing an app (setup wizard)
1. On the TV remote, open the app (wait until it's actually on screen).
2. In `/setup` → Apps, click **Capture app open on TV now**.
3. Name it and click Add. It's saved to `apps.json` and appears on the launcher.

Repeat for each app you want. Remove any with the Remove button.

## The starter list
[`server/apps.sample.json`](../server/apps.sample.json) ships common descriptors (YouTube, Prime, Apple TV, Disney+, Pluto, WatchFree+, ESPN). Copy it to `apps.json` for a head start, but note:

- Plain `ns`/`id` apps (YouTube, Prime) are usually consistent across TVs.
- **Hosted web apps with a `msg` URL can differ by model/region.** If such a tile opens the wrong thing, capture it on your own TV.

## Local web apps (advanced)
You can put any web page on a tile using the generic webview descriptor `ns: 4, id: "3001", msg: "<url>"`. Use the token `SELF` in a URL to mean "this vizio-home device", e.g. `"http://SELF/dashboard"` — handy for a locally hosted dashboard served from the same box. (The Python server expands `SELF` to its own IP:port; the ESP32 expands it to its IP.)

## Editing by hand
`apps.json` format:
```json
{ "apps": [
  { "name": "YouTube", "ns": 5, "id": "1", "msg": "", "c1": "#ff2e2e", "c2": "#7a0000" }
] }
```

## Contributing descriptors
Captured good descriptors for apps or TV models not in the starter list? Please add them — see [CONTRIBUTING.md](../CONTRIBUTING.md). More data makes the starter list work for more people.
