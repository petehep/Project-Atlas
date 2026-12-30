# ATLAS2-PLAN-001: Implementation Plan — Project Atlas V2.0 (ESP32 LED Driver)

| Field | Detail |
|---|---|
| Document ID | ATLAS2-PLAN-001 |
| Version | 1.0 (draft) |
| Project | Project Atlas V2.0 — Master Flightline Clock, ESP32 edition |
| Author | Peter Lochhead Hepburn (with AI assistance) |
| Date | 2026-12-27 |
| Status | DRAFT — for review, no code written yet |
| Supersedes | n/a (new) |

---

## 1. Purpose & Scope

This document is the master implementation plan for **Project Atlas V2.0** — a
re-creation of the Project Atlas "Master Flightline Clock" that replaces the
NovaStar LED sending + receiving cards with an **ESP32 development module**.

**In scope:**
- New PC → ESP32 → HUB75 → LED matrix display path (replacing NovaStar).
- Adaptation/reuse of the V1.0 operator console, timing engine, and data model.
- GPS-disciplined time source on a Linux (or Windows) operator PC.
- Selection and justification of the ESP32 board.

**Out of scope (for now):**
- Changes to the original Project Atlas (V1.0) system.
- Additional display backends (Artnet/DMX, multi-panel arrays beyond current target).
- Physical enclosure redesign (V1.0 3D-print files are reused unchanged).

---

## 2. Relationship to Project Atlas (V1.0)

### 2.1 Separate-system statement

Project Atlas V2.0 is a **separate and self-contained system** from Project
Atlas (V1.0):

- All V2.0 **code, firmware, and documentation live in their own tree**
  (`Project_Atlas_V2.0/`) and are managed independently.
- V1.0 files are **never modified in place**. Where V1.0 assets are reused, they
  are **copied into the V2.0 tree** and adapted there.
- V1.0 remains the reference/fallback NovaStar-based system and continues to work
  exactly as before.

### 2.2 Reuse policy

| V1.0 asset | V2.0 treatment |
|---|---|
| `src/core/engine.py` (AtlasEngine) | **Copy & adapt** — timing/phase logic unchanged; add network streaming of display state |
| `src/core/models.py` (AtlasDisplayModel, HeatConfig) | **Copy & reuse** — the wire-format contract; add a JSON serialiser |
| `src/core/database.py` (SQLite) | **Copy verbatim** — heats + settings persistence unchanged |
| `src/gui/windows.py` (Operator Console) | **Copy & adapt** — add a "network/ESP32" backend + link status |
| `src/gui/themes.py`, `src/gui/lcd_display.py` | **Copy verbatim** — LCD backend retained as an alternative output |
| `src/gui/fonts.py` (5×7 + 3×5 bitmap fonts) | **Copy + port** — reuse on PC; port 3×5 font to ESP32 firmware |
| Design specs (URS-001, DES-001…004, timing logic) | **Reference** — reuse as V2.0 requirements baseline |
| `src/core/timers.py`, `src/core/config.py`, `atlas_config.json` | **Drop** — V1.0 legacy/dead code, not carried forward |

---

## 3. Current (V1.0) architecture — what we are replacing

```
┌───────────────────────────── PC (Mac/Linux dev, Windows prod) ─────────────────────────────┐
│  src/main.py  →  AtlasEngine (1 Hz)  →  AtlasDisplayModel  →  display backend              │
│                                          (model_updated signal)                             │
│  Operator Console (PySide6, 3 tabs: LIVE / SCHEDULE / SETTINGS)                             │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
                        │  HDMI
                        ▼
            ┌─────────────────────────────┐
            │  NovaStar TB40 sending card  │   ← expensive, being removed
            └─────────────────────────────┘
                        │  Ethernet (Cat5)
                        ▼
            ┌─────────────────────────────┐
            │  NovaStar receiving card     │   ← expensive, being removed
            └─────────────────────────────┘
                        │  HUB75 ribbon
                        ▼
            ┌─────────────────────────────┐
            │  P10 LED panels (64×32)      │   ← retained
            │  = 2 wide × 2 tall           │
            └─────────────────────────────┘
```

The `AtlasDisplayModel` carries everything the public display needs every second:

```
local_time, primary_timer, primary_timer_label, primary_timer_color,
band_color, round_number, heat_number, group_letter, thermalling_dir,
direction_arrow, is_armed, planned_open, planned_close
```

This is a small, well-defined payload — ideal to stream to the ESP32.

## 4. Target (V2.0) architecture

```
┌────────────────────────────── Operator PC (Linux or Windows) ──────────────────────────────┐
│  src/main.py  →  AtlasEngine (1 Hz)  →  AtlasDisplayModel                                  │
│  Operator Console (PySide6, reused)                                                         │
│  NEW: NetworkDisplayBackend (serialises model → JSON → WiFi)                                │
│  GPS: gpsd + chrony (Linux)  OR  NMEATime2 (Windows) → disciplines system clock             │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
                        │  WiFi (UDP/TCP, JSON)
                        ▼
            ┌──────────────────────────────────────────────┐
            │  ESP32-S3 development module                  │   ← replaces both NovaStar cards
            │   • WiFi stack (receives display model)        │
            │   • Frame renderer (3×5 / 5×7 bitmap fonts)    │
            │   • HUB75 DMA driver (MatrixPanel-I2S-DMA)     │
            └──────────────────────────────────────────────┘
                        │  HUB75 ribbon
                        ▼
            ┌─────────────────────────────┐
            │  P10 LED panels (64×32)      │   ← retained, unchanged
            └─────────────────────────────┘
```

Mapping to the NovaStar topology it replaces:

| NovaStar role | V2.0 equivalent |
|---|---|
| Sending card (HDMI → Ethernet) | `NetworkDisplayBackend` on PC (model → JSON → WiFi) |
| Receiving card (Ethernet → HUB75) | ESP32 firmware (WiFi → framebuffer → HUB75) |

> **One ESP32 drives all four panels.** The four 32×16 panels are chained
> (panel→panel→panel→panel) with HUB75 ribbons; the ESP32 treats the chain as a
> single 64×32 matrix. You do **not** need one board per panel.

---

## 5. Component mapping (reuse vs new)

| Component | Status | Notes |
|---|---|---|
| `AtlasEngine` (timing/phase logic) | **Reuse + minor change** | Emits `model_updated` as today; no logic change |
| `AtlasDisplayModel` | **Reuse** | Becomes the JSON wire format |
| `HeatConfig`, `AtlasDatabase` | **Reuse** | SQLite unchanged |
| `OperatorWindow` (3-tab console) | **Reuse + minor change** | ESP32 backend only (no simulator); live link/brightness |
| `AtlasLCDDisplay`, `AtlasLEDSimulator` | **Drop** | No simulation this time — build the real display |
| `AtlasBitmapFont` (3×5 / 5×7) | **Reuse + port** | Port 3×5 to firmware |
| `NetworkDisplayBackend` | **NEW** | PC-side network sender |
| Wire protocol (JSON messages) | **NEW** | Spec in §6 |
| ESP32 firmware | **NEW** | Spec in §7 |
| GPS time sync | **NEW (config)** | Spec in §8 |

## 6. PC ↔ ESP32 communication protocol

### 6.1 Transport

- **Primary:** a single **TCP** connection, newline-delimited JSON messages.
  - Reliable, ordered, trivial in Python (`socket`) and C++ (`WiFiClient` +
    `ArduinoJson`), and debuggable.
  - At 1 Hz (one frame/second) TCP latency is irrelevant.
- **Optional later:** UDP for the 1 Hz frame (lower overhead, supports multicast
  to multiple displays). Not required for the first milestone.

### 6.2 Connection model

- ESP32 runs as a **WiFi access point (AP)** by default (`ATLAS2-<id>`) so the
  operator laptop connects directly — no field router required.
- Optional **station (STA)** mode + mDNS hostname (`atlas2.local`) for setups
  that already have a router.
- Credentials/config stored in the ESP32's NVS (non-volatile storage).
- **Why AP by default:** a gliding field has no guaranteed router; the ESP32 being
  its own network makes the link deterministic. Trade-off: while the laptop is
  joined to the ESP32's network it has no internet — irrelevant for running the clock.

### 6.3 Message types (JSON, one object per line)

```jsonc
// Periodic display frame (PC → ESP32, 1 Hz)
{ "type": "frame", "seq": 42,
  "local_time": "13:04:05",
  "heat_id": "RD1 HT3 GPA →",
  "label": "ENTER NOW",
  "timer": "03:21",
  "timer_color": "#00FF00",
  "band_color": "#004400",
  "armed": true,
  "planned_open": "13:00", "planned_close": "13:05" }

// Control (PC → ESP32, on demand)
{ "type": "brightness", "value": 80 }        // 0–100
{ "type": "clear" }                          // blank the panels
{ "type": "ping" }                           // heartbeat / link check

// Status (ESP32 → PC, occasional)
{ "type": "status", "fw": "0.1.0", "uptime_s": 1234, "wifi_rssi": -52 }
{ "type": "ack", "for": "brightness" }
```

### 6.4 Behaviour rules

- A missing `frame` for > 3 s → ESP32 shows a **"NO SIGNAL"** fallback so the
  display never silently freezes.
- `seq` increments each frame; the ESP32 ignores out-of-order frames (protects
  against any future UDP switch).
- Brightness applies immediately (PWM / global luminance), matching V1.0's
  live-brightness behaviour.
- On PC shutdown/crash the TCP socket closes → ESP32 returns to "NO SIGNAL"
  (analogous to V1.0's "send CLEAR frame before exit" comment, now automatic).

---

## 7. ESP32 firmware design (Phase 1)

- **Framework:** Arduino (via **PlatformIO**) — broad library support, fast to
  iterate, consistent with the hobby/field-deployment context.
- **HUB75 driver library:** `ESP32-HUB75-MatrixPanel-I2S-DMA`
  (mrcodetastic) — the de-facto ESP32 matrix driver; supports chaining and
  brightness control.
- **JSON parsing:** `ArduinoJson`.
- **Tasks (FreeRTOS):**
  1. **Network task** — accept/keep-alive the TCP socket, receive lines, parse JSON.
  2. **Render task** — write the current display state into the framebuffer using
     the ported 3×5 font (5×7 for larger/128×64 arrays later).
  3. The HUB75 DMA refresh runs in the driver's own task; user code just draws.
- **Rendering:** reproduce the V1.0 6-row public layout on a 64×32 panel:
  time (cyan) / heat+direction (yellow) / phase label (phase colour) / timer
  (phase colour) / status band. Fonts ported from `src/gui/fonts.py` (3×5).
- **Config:** WiFi mode + credentials + panel geometry (64×32, chain length) in
  NVS; a tiny serial console for first-time setup.

**Panel geometry note:** the V1.0 target is 64×32 (4× P10 panels, 2×2). The
MatrixPanel-I2S-DMA library drives this comfortably on an ESP32-S3.

## 8. GPS time sync strategy

See `ATLAS2-TIM-001_GPS_Time_Sync.md`. Summary:

- The existing **GlobalSat BU-353N5** (USB NMEA, Prolific PL2303, 4800 baud) is
  the time reference.
- **Linux (recommended):** `gpsd` reads `/dev/ttyUSB0` → `chrony` disciplines the
  system clock via the `SHM 0` refclock. NMEA-only accuracy (~tens of ms) is
  more than enough for a 1-second-resolution flightline clock.
- **Windows (fallback):** NMEATime2 (already owned) — the current V1.0 approach.
- **Verdict:** Linux **can** use this exact receiver, so a **Linux operator PC**
  is viable and preferred (no licence/driver quirks, standard `chrony` tooling).

The GPS keeps the **operator PC** clock accurate; the ESP32 is a *display only*
device and does not need its own RTC/GPS (it receives already-formatted time).

---

## 9. Hardware & wiring notes

| Item | Detail |
|---|---|
| ESP32 | ESP32-S3 dev module (see `ATLAS2-HW-001`) |
| Panel geometry | 4× 32×16 P10 panels chained = 64×32, driven by one ESP32-S3 |
| Logic level | ESP32 is 3.3 V; many P10 panels want 5 V signalling → add a **74HCT245 level shifter** for reliable CLK/LAT/OE/RGB/addr lines |
| Panel power | Separate **5 V high-current PSU** (LEDs draw amps; never power panels from the ESP32's regulator) |
| Field power | Reuse V1.0 plan: 200 Ah lithium + DC-DC converters |
| Enclosure | Reuse V1.0 `3D Print Files/` (Clockbox) — the ESP32 + shifter fit in a far smaller box than the NovaStar cards |
| Cabling | Short HUB75 ribbons; keep power and data separated |

---

## 10. Phased implementation plan

### Phase 0 — Planning (current)
- [x] Read V1.0 code + docs.
- [x] Produce this plan + architecture + board/GPS docs.
- [ ] Owner review & approval.

### Phase 1 — Proof of concept (ESP32 → panels)
- [ ] Flash a test pattern + scrolling clock onto the ESP32-S3 driving 64×32
      panels via MatrixPanel-I2S-DMA. Validate wiring/level-shift/power.

### Phase 2 — Network link
- [ ] ESP32 firmware: TCP + JSON frame receiver + ported 3×5 font + 6-row render.
- [ ] PC: `NetworkDisplayBackend` that serialises `AtlasDisplayModel` to JSON and
      streams it at 1 Hz. Verify with the V1.0 operator console (adapted copy).

### Phase 3 — Full operator console integration
- [ ] Adapt `OperatorWindow` to expose the ESP32 backend + live link/brightness.
- [ ] Brightness, clear, auto-reconnect, and "NO SIGNAL" fallback.

### Phase 4 — Time source
- [ ] Configure `gpsd` + `chrony` on the Linux PC (or NMEATime2 on Windows).
- [ ] Verify clock discipline and end-to-end heat phase accuracy.

### Phase 5 — Field hardening & docs
- [ ] Enclosure fit, field wiring, on-boot auto-connect, watchdog.
- [ ] Operator quick-reference + deployment guide.

---

## 11. Risks & open questions

| Risk | Severity | Mitigation |
|---|---|---|
| 3.3 V ↔ 5 V HUB75 level mismatch | Medium | 74HCT245 shifter; validate early in Phase 1 |
| Panel current draw / power | Medium | Dedicated 5 V PSU; reuse V1.0 power plan |
| WiFi range at field | Low–Medium | AP mode at the clock; external antenna if needed |
| ESP32-C3 not capable (see HW doc) | — | Use ESP32-S3 (not C3) |
| JSON overhead vs low-end ESP32 | Low | S3 has ample RAM/CPU; 1 Hz trivially fine |
| OS choice | Resolved | Linux chosen (gpsd + chrony); Windows remains a documented fallback |

**Decisions (owner-confirmed 2026-12-27):**
1. ✅ Display = **4× 32×16 P10 panels chained into a single 64×32 matrix, driven by ONE ESP32-S3**.
2. ✅ Operator PC = **Linux** (GPS via gpsd + chrony).
3. ✅ WiFi = **AP mode by default**; STA/mDNS kept as a config option.
4. ✅ **No simulator/LCD backends** — build and drive the real LED display directly.

---

## 12. Board recommendation (summary)

**Use the ESP32-S3 you already own.** It is the best of your three boards for
HUB75 driving. Keep the ESP32-WROOM-32D as a spare/test unit. Do **not** use the
ESP32-C3 for this job. Full rationale in `ATLAS2-HW-001_ESP32_Board_Selection.md`.



