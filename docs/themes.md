# Theming the launcher

The launcher's look is driven by your config and a set of built-in themes. You can pick a theme in the setup wizard, override individual colors, or write your own.

## Built-in themes
Set `"theme"` in config (or pick it in setup):

| key | look |
|---|---|
| `heatwave` | 80s Memphis / synthwave sunset (decorative shapes + sun) |
| `midnight` | clean dark, cool blue glow |
| `paper` | bright, minimal, light background |
| `terminal` | retro green-on-black, sharp corners |
| `calm` | soft teal/sand nature gradient |

## Quick overrides (no code)
`custom_theme` overrides any CSS variable on top of the chosen theme. Example config:

```json
{
  "theme": "midnight",
  "custom_theme": { "--accent": "#39ff88", "--accent2": "#00d0ff" }
}
```

Useful variables:

| variable | meaning |
|---|---|
| `--bg1`…`--bg4` | background gradient stops |
| `--fg` | main text color |
| `--accent` | clock + focus outline |
| `--accent2` | highlight (decor, labels) |
| `--ink` | shadow / outline color |
| `--display` | heading font (`Bungee` or `Space Grotesk`) |
| `--radius` | tile corner radius |

## Add a whole new theme
Themes are defined in the `THEMES` object near the top of the `<script>` in [`server/web/launcher.html`](../server/web/launcher.html). Copy a block, change the values, give it a key:

```js
mytheme: { decor:"none", font:"Space Grotesk", vars:{
  "--bg1":"#101014","--bg2":"#1a1a24","--bg3":"#14141c","--bg4":"#0a0a10",
  "--ink":"#05050a","--fg":"#f0f0ff","--accent":"#ff4d88","--accent2":"#4dd0ff","--display":"Space Grotesk"} }
```

Then add `mytheme` to the `THEME_SWATCH` list in [`server/web/setup.html`](../server/web/setup.html) so it shows in the wizard. On ESP32, re-run `pio run -t uploadfs` after editing.

## Tile colors
Each app tile has `c1`/`c2` gradient colors in `apps.json`. The setup wizard assigns a palette automatically; edit them there or in the file.

## Fonts
The launcher loads Google Fonts (Bungee, Space Grotesk) over the internet from the TV's browser. If your TV has no internet, text falls back to a system font — still readable. To use other fonts, add them to the `FONTS` map in `launcher.html`.

> Design tip: TVs are viewed from across the room. Keep type large, contrast high, and leave a dark scrim behind text (the themes already do). Avoid thin light text on light backgrounds.
