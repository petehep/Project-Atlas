# ATLAS2-ARC-001: System Architecture — Project Atlas V2.0

| Field | Detail |
|---|---|
| Document ID | ATLAS2-ARC-001 |
| Version | 1.0 |
| Date | 2026-12-27 |
| Status | Draft |

---

## 1. Overview

Project Atlas V2.0 is the Master Flightline Clock (F3K gliding) re-architected to
replace the NovaStar LED sending + receiving cards with an ESP32-S3 driving the
LED matrix directly over HUB75. The race-timing engine, schedule persistence, and
operator console remain on a laptop (Linux or Windows).

```
┌── Operator PC ──────────────────────────────────────────────────────────┐
│  AtlasEngine (1 Hz) ──► AtlasDisplayModel ──► NetworkDisplayBackend      │
│  Operator Console (LIVE / SCHEDULE / SETTINGS)                           │
│  SQLite (heats + settings)      GPS: gpsd+chrony (Linux) / NMEATime2     │
└──────────────────────────────────────────────────────────────────────────┘
        │ WiFi — newline-delimited JSON (TCP)
        ▼
┌── ESP32-S3 ──────────────────────────────────────────────────────────────┐
│  Network task (TCP + JSON) ──► Render task (bitmap fonts) ──► HUB75 DMA  │
└──────────────────────────────────────────────────────────────────────────┘
        │ HUB75 ribbon
        ▼
┌── LED matrix ────────────────────────────────────────────────────────────┐
│  P10 panels, 64×32 (2 wide × 2 tall)                                     │
└──────────────────────────────────────────────────────────────────────────┘
```

---

## 2. Architectural principle (carried over from V1.0)

The **signal/observer** pattern is preserved. The engine broadcasts an immutable
`AtlasDisplayModel` snapshot every second; display backends are interchangeable
observers implementing:

- `update_model(model)` — receive the 1 Hz snapshot.
- `set_brightness(value)` — live brightness 0–100.

V2.0 adds a **new observer** (`NetworkDisplayBackend`) that serialises the same
snapshot to JSON and sends it over WiFi. It is the **only** display backend in
V2.0 — the V1.0 `AtlasLEDSimulator` / `AtlasLCDDisplay` / `AtlasHDMIOutput`
backends are not carried forward (owner decision: go straight to the real display).

---

## 3. PC-side architecture (Python, reused from V1.0)

| Module | Origin | Role |
|---|---|---|
| `main.py` | reused | bootstrap + backend factory |
| `core/engine.py` | reused | 1 Hz tick, phase logic (WAITING → TRACK OPENS IN → ENTER NOW → HEAT TIME REMAINING → COMPLETED) |
| `core/models.py` | reused | `AtlasDisplayModel` / `HeatConfig` (→ JSON) |
| `core/database.py` | reused | SQLite (heats + settings) |
| `gui/windows.py` | adapted | add ESP32 backend + link status |
| `gui/network_display.py` | **new** | JSON-serialise model → TCP stream (the only display backend) |
| `gui/themes.py` | reused | operator console styling |
| `gui/fonts.py` | reused + ported | 3×5 font ported to firmware |
| `gui/led_simulator.py`, `lcd_display.py` | **dropped** | no simulator/LCD in V2.0 |

## 4. ESP32-side architecture (C++/Arduino, new)

| Concern | Choice |
|---|---|
| Framework | Arduino on PlatformIO |
| HUB75 driver | `ESP32-HUB75-MatrixPanel-I2S-DMA` |
| JSON | `ArduinoJson` |
| Network | WiFi AP (default) or STA + mDNS |
| Tasks | network task + render task + driver DMA task |
| Fonts | 3×5 font ported from `src/gui/fonts.py` |
| Config | NVS (WiFi, panel geometry, hostname) |

## 5. Data contract

The wire format is a JSON projection of `AtlasDisplayModel` (see
`ATLAS2-PLAN-001` §6). It carries: time, heat identity, phase label, timer value
+ colour, status-band colour, armed flag, and planned open/close.

## 6. Failure behaviour

- PC unreachable / socket closed → ESP32 shows **"NO SIGNAL"**.
- Frame gap > 3 s → **"NO SIGNAL"** (display never freezes silently).
- ESP32 power-cycles → re-joins network and resumes on next frame automatically.
