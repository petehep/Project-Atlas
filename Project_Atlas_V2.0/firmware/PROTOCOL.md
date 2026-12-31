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

## USB serial debug commands (115200)
| Line | Effect |
|---|---|
| `?` | one-off dump of `[MAP]` (virtual→DMA corners) + `[STAT]` (clk/depth/trans/refresh) |
| `dbg1` | enable live trace: `[DBG] connect/frame/clear/nosignal` events |
| `dbg0` | disable trace |
| any JSON | same handling as TCP frames (test injection without WiFi) |
