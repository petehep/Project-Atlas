# System Patterns — ATLAS V2.0

## High-level architecture
V2.0 preserves V1.0's **Model-View-Controller / Mediated Observer** pattern and
adds a **network display backend** + an **ESP32 firmware** display driver.

```
src/main.py  (PC — bootstrap, backend factory)
├── core/   engine.py (1 Hz), database.py (SQLite), models.py (Pydantic)
├── gui/    windows.py (Operator Console), themes.py, fonts.py,
│           led_simulator.py, lcd_display.py,
│           network_display.py   ← NEW (model → JSON → WiFi)
└── firmware/ (ESP32-S3, Arduino/PlatformIO)
    └── main.cpp — TCP+JSON receive → render (3×5 font) → HUB75 DMA
```

## Signal/observer contract (unchanged)
`AtlasEngine` emits `model_updated(object)` every second. Each display backend
implements `update_model(model)` and `set_brightness(value)`. V2.0's new backend
(`NetworkDisplayBackend`) simply serialises `model` to JSON and streams it over a
TCP socket instead of painting to a window.

## Display backends (V2.0)
| id | class | notes |
|----|-------|-------|
| `network` | NetworkDisplayBackend | **the only backend** — sends JSON to ESP32 |

> No simulator/LCD backends in V2.0 — the real LED display is the only output
> (owner decision).

The backend lives in `src/gui/network_display.py` (`NetworkDisplayBackend`), which
serialises `AtlasDisplayModel` to newline-delimited JSON over TCP :4001. The V1.0
`engine.py` / `models.py` / `database.py` / `windows.py` / `themes.py` are reused
(copied into `src/`); `led_simulator.py` / `lcd_display.py` are not carried forward.

## Wire protocol
Newline-delimited JSON over TCP. Frame every 1 s (`type:"frame"`, `seq`, display
fields), plus control (`brightness`, `clear`, `ping`) and status (`status`, `ack`).
See `docs/ATLAS2-PLAN-001` §6.

## Failure behaviour (new)
- Socket closed or frame gap > 3 s → ESP32 renders **"NO SIGNAL"**.
- `seq` guards against out-of-order frames.

## Reuse boundary (IMPORTANT)
- **Reused verbatim/adapted:** engine, models, database, operator console, themes,
  fonts, design specs.
- **Dropped:** V1.0 `core/timers.py`, `core/config.py`, `atlas_config.json` (dead code).
- **New:** `gui/network_display.py`, ESP32 firmware, wire protocol docs.
