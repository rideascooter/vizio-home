# Privacy, safety & reducing TV ads

## What vizio-home does and doesn't do
- It makes **no changes to the TV's software**. No rooting, no firmware mods, nothing that voids a warranty. It only uses SmartCast's own pairing + launch API — the same one Vizio's mobile app uses.
- It's **fully reversible**: unplug the device and the TV behaves exactly as before. To fully undo, factory-reset the TV (which also clears the pairing).
- **Your data stays on your device.** The pairing token and config live in local files (`token.txt`, `config.json`), git-ignored, never uploaded.

## What talks to the internet
- **The weather lookup** (optional): `ip-api.com` for approximate location and `open-meteo.com` for the forecast. Turn it off with `weather_enabled: false`, or set a fixed location so no IP lookup happens.
- **Fonts**: the TV's browser loads Google Fonts for the launcher. Cosmetic; disable by editing `launcher.html`.
- **Your apps**: when you launch Netflix/YouTube/etc., those talk to their own servers as usual. vizio-home isn't in that path.
- vizio-home itself has **no telemetry** and phones nothing home.

## Reducing SmartCast ads & tracking (the TV's own settings)
vizio-home replaces the *home screen experience*, but you should also turn down Vizio's data collection in the TV's menus. These are the TV's own settings — vizio-home doesn't change them for you:

- **Menu → System → Reset & Admin → Viewing Data** → turn **off** (this is Vizio's ACR / "Inscape" content recognition).
- **Menu → System → Reset & Admin → Advertising** → **Limit Ad Tracking: On**, and **Reset Advertising ID**.
- Review any "Smart Interactivity" / "Viewing Information Services" toggles and disable them.

Exact menu names vary by firmware year. These reduce tracking and ad personalization but can't remove every ad surface Vizio builds into the platform — which is part of why a custom launcher is nice.

## Keep your pairing token private
`token.txt` grants control of your TV to anyone on your network who has it. It's git-ignored by default — **never commit it** or share it. If you think it leaked, factory-reset the TV to invalidate it and re-pair.
