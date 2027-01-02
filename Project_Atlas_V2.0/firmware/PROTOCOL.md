# Atlas V2.0 — ESP32 frame protocol

The ESP32-S3 runs a WiFi AP and accepts **newline-delimited JSON** on TCP port
**4001**. The same messages are accepted over USB serial (115200) — handy for
testing without WiFi.

## Connection
| | |
|---|---|
| WiFi SSID | `ATLAS2-CLOCK` |
| Password | `flightline` |
| ESP32 address | `192.168.4.1` (softAP default) |
| Port | `4001` |

## Messages (one JSON object per line)

### frame — render a flightline frame
```json
{"type":"frame","local_time":"14:05:09","round":"1","heat":"3","group":"A",
 "dir":"L","label":"TRACK OPENS IN","timer":"05:00",
 "timer_color":"#00FF00","band_color":"#333333","armed":true}
```
| Field | Meaning |
|---|---|
| `local_time` | `HH:MM:SS` string — **displayed as-is; host owns time accuracy** |
| `round`, `heat`, `group` | heat identity ("RD1 HT3 GPA") |
| `dir` | `"L"`/`"R"` → `<-`/`->` arrow (anything else → `-`) |
| `label` | phase label (auto-shortened, e.g. "TRACK OPENS IN"→"OPEN IN") |
| `timer` | `MM:SS` primary timer |
| `timer_color`, `band_color` | `#RRGGBB` |
| `armed` | true → show heat/label/timer rows; false → show "WAITING" |

### brightness — 0..100 %
```json
{"type":"brightness","value":100}
```

### clear — drop back to the NO SIGNAL screen
```json
{"type":"clear"}
```

## Behaviour notes
- The frame is displayed until **30 s** after the last frame
  (`NO_SIGNAL_MS`, set 3000 for production) — the console should **stream
  frames continuously** (V1 console behaviour, ~1/s).
- **Time accuracy**: the firmware has no clock of its own; `local_time` comes
  from the console. Keep the V1.0 GPS discipline on the host (gpsd+chrony /
  NMEATime2) — see `STATE.md` §6.

## Protocol v2 — onboard control (smart display, ATLAS2-PLAN-002)

Newline-delimited JSON on **TCP 4001** and **USB serial** (115200). One command
per line. Unknown types are ignored (never crash).

| Command | Payload / example |
|---|---|
| `get_status` | `{"type":"get_status"}` → `{"type":"status","time":<epoch>,"tz_offset":<secs>,"fix":bool,"brightness":0-100,"schedule":[{...}]}` |
| `set_schedule` | `{"type":"set_schedule","heats":[...]}` — replaces the whole list (statuses preserved by matching id) |
| `add_heat` | `{"type":"add_heat","round":"1","heat":"3","group":"A","dir":"L","track_open":<epoch>,"track_close":<epoch>,"heat_end":<epoch>}` |
| `update_heat` | same as `add_heat` + `"id":<n>` |
| `delete_heat` | `{"type":"delete_heat","id":<n>}` |
| `clear_schedule` | `{"type":"clear_schedule"}` |
| `cancel_active` | `{"type":"cancel_active"}` (marks ACTIVE heat CANCELLED) |
| `brightness` | `{"type":"brightness","value":0-100}` (persisted in NVS since 1/1/2027) |
| `set_tz_offset` | `{"type":"set_tz_offset","seconds":3600}` (persisted) |
| `set_time` | `{"type":"set_time","epoch":<n>}` — manual fallback when no GPS; persisted as the NVS clock seed (see below) |
| `tune` | `{"type":"tune","brightness":N}` and/or `{"type":"tune","lat_blanking":N}` — live driver tweaks, no reboot |
| `set_profile` | `{"type":"set_profile","n":0-7}` — save drive profile to NVS + reboot into its test screen (see STATE.md §10) |
| `test_mode` | `{"type":"test_mode"}` — static PROFILE TEST judging screen, onboard engine paused (RAM only) |
| `test_end` | `{"type":"test_end"}` — exit test mode, resume normal rendering |

Heat object shape (v2):
`{"id":1,"round":"1","heat":"3","group":"A","dir":"L","track_open":<epoch>,"track_close":<epoch>,"heat_end":<epoch>,"status":"READY"}`.

Times are **epoch seconds**, interpreted against the ESP32's clock (the source
of truth). Clients should read `get_status().time` on connect and offset their
own epoch computations.

### Clock persistence (1/1/2027)

The board has no RTC, so after a power cycle the clock used to be dead until a
GPS fix or a manual `set_time` — and the onboard engine refuses to run without
a valid clock (added heats never appeared). Now:

- While the clock is valid, the epoch is written to **NVS** (`last_epoch`) every
  10 s, and immediately on `set_time`.
- At boot the clock resumes from that seed. Accuracy degrades with downtime —
  correct it with the phone webapp's **SET CLOCK FROM PHONE** button (or a GPS
  fix once the BN-220 is wired).
- `brightness` is also persisted across power cycles.

### Phone webapp

The ESP32 serves a control page on **port 80** (`http://192.168.4.1/` on the
ATLAS2-CLOCK AP): heat list, add/delete, brightness, **SET CLOCK FROM PHONE**,
and clear schedule. Endpoints: `GET /`, `GET /api/status`, `POST /api/cmd`
(body = one JSON command, as above; replies with fresh status).

## USB serial debug commands (115200)
| Line | Effect |
|---|---|
| `?` | one-off dump of `[MAP]` (virtual→DMA corners) + `[STAT]` (clk/depth/trans/refresh) |
| `dbg1` | enable live trace: `[DBG] connect/frame/clear/nosignal` events |
| `dbg0` | disable trace |
| any JSON | same handling as TCP frames (test injection without WiFi) |
