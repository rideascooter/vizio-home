# The /api contract

Both backends (Python server and ESP32 firmware) implement the **same HTTP API**, and the shared launcher/setup pages talk to it. Keep them in sync when contributing.

Base: `http://<device-ip>:8777` (Python) or `http://<device-ip>` (ESP32, port 80).

## Pages
| Method | Path | Returns |
|---|---|---|
| GET | `/` | the launcher page (HTML) |
| GET | `/setup` | the setup wizard (HTML) |

## Config & apps
| Method | Path | Body / result |
|---|---|---|
| GET | `/api/config` | current config JSON |
| POST | `/api/config` | merge given keys into config → `{ok:true}` |
| GET | `/api/apps` | `{apps:[...]}` (with `SELF` expanded to the device host) |
| POST | `/api/apps` | replace apps with `{apps:[...]}` → `{ok:true}` |

## TV control
| Method | Path | Notes |
|---|---|---|
| GET | `/api/current` | `{ok, app:{ns,id,msg}}` — what's running on the TV |
| GET | `/api/launch?ns=&id=&msg=` | launch an app/URL on the TV |
| POST | `/api/launch_home` | (re)launch the vizio-home launcher on the TV |
| POST | `/api/pair/start` | ask the TV to show a pairing PIN → `{ok}` |
| POST | `/api/pair/finish` | `{pin}` → stores AUTH token → `{ok}` |
| GET | `/api/discover` | `{tvs:[{ip,name}]}` (Python scans the subnet; ESP32 returns `[]`) |

## Weather & misc
| Method | Path | Notes |
|---|---|---|
| GET | `/api/weather` | `{ok,temp,icon,label,city}` (cached 10 min) |
| GET | `/api/pause?on=1\|0` | pause/resume the watchdog (Python) |
| POST | `/api/wifi` | ESP32 only: `{ssid,pass}` → save + reboot |

## Underlying SmartCast calls (reference)
The backends wrap these TV endpoints on `https://<tv-ip>:7345` (self-signed cert, `AUTH` header after pairing):
- `PUT /pairing/start`, `PUT /pairing/pair`
- `GET /app/current`
- `PUT /app/launch` with `{"VALUE":{"MESSAGE":url,"NAME_SPACE":ns,"APP_ID":id}}`

The launcher itself is launched as the generic webview: `NAME_SPACE 4, APP_ID "3001", MESSAGE=<launcher url>`. The SmartCast home screen is detectable as `APP_ID "1"` / a MESSAGE containing `"app":"home"`.
