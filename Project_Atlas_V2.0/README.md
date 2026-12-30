# Project Atlas V2.0

## Master Flightline Clock — ESP32 LED Driver Edition

Project Atlas V2.0 is a **separate, self-contained system** from the original
Project Atlas (V1.0). It keeps the same product — the Master Flightline Clock
for competitive F3K glider racing (Southern Soaring League) — but replaces the
expensive **NovaStar sending + receiving card** LED path with a low-cost
**ESP32 development module** driving the LED matrix directly over HUB75.

---

## Relationship to Project Atlas (V1.0)

> **IMPORTANT — V2.0 is a separate system.**

| | Project Atlas (V1.0) | Project Atlas V2.0 |
|---|---|---|
| Location | `project_atlas/` | `project_atlas/Project_Atlas_V2.0/` |
| Public display path | PC → HDMI → NovaStar TB40 → receiving card → HUB75 → panels | PC → WiFi → ESP32 → HUB75 → panels |
| Hardware cost | High (NovaStar sending + receiving cards) | Low (one ESP32 dev board) |
| Code / docs | Unchanged, still Novastar-based | Separate tree, own docs + firmware |
| Status | Working prototype (v1.9.0) | Planning / design only (no code yet) |

V1.0 is **not** modified or retired by this work. It remains the NovaStar-based
system. V2.0 **reuses** V1.0 code and documentation *where it makes sense* (timing
engine, data models, operator console, bitmap fonts, design specs) by
**copying/adapting them into the V2.0 tree** — never by editing the V1.0 files
in place.

---

## What changes in V2.0

The NovaStar topology works like this: a **sending card** takes the PC's video
signal and streams it over Ethernet to a **receiving card** at the panels, which
drives them over HUB75. In V2.0 both of those cards are replaced by **one ESP32**:

```
V1.0:  PC ──HDMI──► [NovaStar sending card] ──Ethernet──► [receiving card] ──HUB75──► LED panels
V2.0:  PC ──WiFi──► [ESP32 (WiFi + HUB75 driver)] ──HUB75──► LED panels
```

- The **operator console** (and all race-timing / scheduling logic) stays on the
  laptop, reusing the V1.0 PySide6 + SQLite code almost unchanged.
- A **new network display backend** on the PC serialises the display state and
  sends it to the ESP32 over WiFi.
- The **ESP32 firmware** (new) receives that state and renders it to the LED
  matrix using the same bitmap fonts.

---

## Repository structure (planned)

```
Project_Atlas_V2.0/
├── README.md                        ← you are here
├── docs/
│   ├── ATLAS2-PLAN-001_Implementation_Plan.md
│   ├── ATLAS2-ARC-001_System_Architecture.md
│   ├── ATLAS2-HW-001_ESP32_Board_Selection.md
│   └── ATLAS2-TIM-001_GPS_Time_Sync.md
├── memory-bank/                     ← Cline memory bank (V2.0)
├── src/                             ← (future) adapted operator console + network backend
├── firmware/                        ← (future) ESP32 firmware (PlatformIO/Arduino)
└── hardware/                        ← (future) wiring diagrams, BOM, enclosure notes
```

> `src/`, `firmware/`, and `hardware/` are placeholders — **no code has been
> written yet** (per owner's instruction). The plan and design documents are the
> current deliverables.

---

## Confirmed decisions (owner, 2026-12-27)

1. **Display:** 4× 32×16 P10 panels chained into one **64×32** matrix — driven by
   **a single ESP32-S3** (panels chain panel→panel→panel→panel; no board per panel).
2. **Operator PC:** **Linux** (GPS-disciplined clock via `gpsd` + `chrony`).
3. **WiFi:** **AP mode by default** (the ESP32 hosts its own WiFi network);
   STA/mDNS kept as a config option.
4. **No simulator/LCD** — go straight to driving the real LED display.

---

## Current status

**Phase 0 — Planning & design.** Documentation only. No production or firmware
code has been written for V2.0.

Start with [`docs/ATLAS2-PLAN-001_Implementation_Plan.md`](docs/ATLAS2-PLAN-001_Implementation_Plan.md).

---

## Quick answers (see docs for detail)

- **Recommended ESP32 board:** the **ESP32-S3** you already own.
  (`docs/ATLAS2-HW-001_ESP32_Board_Selection.md`)
- **GPS time sync on Linux:** **yes** — your GlobalSat BU-353N5 works on Linux
  via `gpsd` + `chrony`, so a **Linux PC** is viable.
  (`docs/ATLAS2-TIM-001_GPS_Time_Sync.md`)

---

## Owner

Peter ("petehep") Lochhead Hepburn — Adelaide, South Australia.
