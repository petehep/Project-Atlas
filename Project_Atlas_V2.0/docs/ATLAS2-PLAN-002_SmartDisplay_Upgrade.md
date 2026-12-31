# ATLAS2-PLAN-002 — Smart Display Upgrade

**Status:** PROPOSED (owner approved the direction 31/12/2026 — not started).
**Supersedes part of:** ATLAS2-PLAN-001 (operator-PC-centric architecture).

---

## 1. Goal

Move all **control and timing logic into the ESP32-S3 display unit**, so the
display is a self-contained clock:

- the ESP32 runs the schedule state machine itself (no per-second frame
  streaming needed),
- the ESP32 gets its own accurate time source (GPS module),
- the laptop console and a future iPhone app become thin *configuration*
  clients that send commands, not continuous streams.

Result: the display keeps running even if every client disconnects, locks its
screen, or dies — and phone control becomes practical (iOS suspends background
apps, which the current stream-based design cannot tolerate).

---

## 2. Why (problems with today's architecture)

| Problem today | After this upgrade |
|---|---|
| Display dies (NO SIGNAL) 30 s after the console stops streaming | Display runs indefinitely from its onboard schedule |
| iOS apps get suspended → can't stream 1 Hz → phone console impossible | Clients only send occasional commands; display doesn't need them |
| Time accuracy depends on the PC clock (GPS→PC) | GPS module on the ESP32 → display time is GPS-accurate by itself |
| Two clocks (PC + display) can disagree | ESP32 clock is the single source of truth; clients can sync from it |

---

## 3. Is the ESP32-S3 powerful enough? (YES — with numbers)

- **CPU:** dual-core Xtensa LX7 @ 240 MHz. The pixel output is hardware-driven
  (LCD_CAM peripheral + GDMA); the CPU does no per-pixel work.
- **Current footprint:** firmware is 936 KB of 16 MB flash (6%), 48 KB of
  512 KB SRAM (10%). The 8 MB PSRAM is essentially unused.
- **New workload:** a 1 Hz state machine (~100 lines of C++), a few KB of JSON
  in flash, NMEA sentence parsing at 9600 baud (a few hundred bytes/second),
  and the existing WiFi AP + TCP server. Estimated CPU load: <5% of one core.
- **Conclusion:** trivial for the S3. The only genuine constraint is the lack
  of a battery-backed RTC — see §5/§11 (time at boot).

---

## 4. Target architecture

```
        GPS satellites
             |
   [GPS module]--UART--[ ESP32-S3  (WiFi AP "ATLAS2-CLOCK") ]
                             |             |
                       (HUB75 DMA)     (TCP 4001, JSON commands)
                             |             |
                       [4x LED panels]   [laptop console]  [iPhone app]
                                          (thin client)    (thin client)
```

The ESP32 owns: time, the heat schedule, the phase state machine, brightness,
and rendering. Clients own: entering/editing heats, changing brightness,
clearing the schedule — occasional commands, nothing time-critical.

---

## 5. Hardware change: GPS module

- **Module:** BN-220 (small, 3.3–5 V) or NEO-6M (common, has USB variant for
  bench testing). A module with a backup battery (e.g. BN-880Q) reduces cold
  start fix time — recommended for production.
- **Wiring (suggested, all free on the Atlas harness):**
  - VCC → 5 V (USB supply rail; ~50 mA)
  - GND → GND
  - GPS TX → ESP32 **GPIO 11** (UART RX)
  - GPS RX → ESP32 **GPIO 12** (UART TX — optional, one-way parsing suffices)
  - Alternatives: GPIO 13/14 or 17/21 (all unused by HUB75: R1=4,G1=5,B1=6,
    R2=7,G2=15,B2=16,A=18,B=8,C=3,D=10,CLK=41,LAT=40,OE=2).
- **UART:** 9600 8N1, NMEA sentences. Parse `$GPRMC` (time HHMMSS, date DDMMYY,
  validity flag) and `$GPGGA` (fix quality). Accept only valid fixes.
- **Antenna placement:** the module needs sky view (window or outdoors). Mount
  it on/behind the display unit; keep it away from the panels' power wiring.

---

## 6. Firmware design (atlas2_clock.ino, same sketch)

### 6.1 New modules (inside the existing sketch or small headers)

| Module | Responsibility |
|---|---|
| `TimeService` | GPS NMEA parsing; tracks fix status, UTC + local time, date; drift fallback |
| `Schedule` | heat list CRUD; persists to LittleFS as JSON; statuses READY/ACTIVE/COMPLETED/CANCELLED |
| `Engine` | 1 Hz tick: port of `src/core/engine.py` (rules in §6.3) |
| `Protocol` | JSON command handling — protocol v2 (commands) + legacy v1 (frames) |
| Render (existing) | display layout, unchanged |

### 6.2 Time service

- On valid GPS fix: set epoch seconds; compute local time (owner configures a
  fixed UTC offset — UK venue: BST/GMT — expose `{"type":"set_tz_offset"}`).
- On boot before a fix: display a **"WAITING FOR TIME"** screen (time row shows
  `--:--:--`); schedule timers only start once time is valid.
- If GPS is lost mid-day: continue on the last epoch + crystal tick count
  (typical drift 1–2 s/day — acceptable; document in manual).
- Optional: NTP/Sntp via a client's internet is OUT OF SCOPE (the AP has no
  internet). GPS is the source of truth; a manual `{"type":"set_time"}` command
  exists for indoor fallback (see Risks §11).

### 6.3 Schedule engine — exact port of engine.py

Tick every 1000 ms:

1. `now = epoch seconds from TimeService` (skip tick entirely if time invalid).
2. If no ACTIVE heat:
   - next = earliest READY heat with `track_close > now`;
   - if none → `armed=false`, show **WAITING** (grey, no identity);
   - if `next.track_open - now <= 900` → mark it **ACTIVE**;
   - else → `armed=true`, show its identity + label **WAITING**, timer `--:--`
     (i.e. "what is coming up").
3. If a heat is ACTIVE:
   - `armed=true`, show identity (`RD<r> HT<h> GP<g> <arrow>`);
   - `now < track_open`  → label **TRACK OPENS IN**,       timer = track_open − now, yellow;
   - `track_open ≤ now < track_close` → label **ENTER NOW**, timer = track_close − now, green;
   - `track_close ≤ now < heat_end` → label **HEAT TIME REMAINING**, timer = heat_end − now, red;
   - `now ≥ heat_end` → mark **COMPLETED**, `armed=false` → back to WAITING logic.
4. Timers format `MM:SS` (mins = seconds/60, no hours cap needed for heats).
5. Render the current state (same full-screen layout as the 31/12 build:
   time scale-3, heat/label scale-2, timer scale-4; no band).

### 6.4 Persistence (LittleFS)

- `/schedule.json` — the heat list with statuses, written ONLY on schedule
  mutations (flash wear negligible).
- Last-known GPS time+date in NVS (survives reboot; used as a sanity seed while
  waiting for the next fix — display still waits for a real fix before running
  timers, to avoid a wrong clock).

### 6.5 Protocol v2 (newline-delimited JSON on TCP 4001 and USB serial)

Client → ESP32:

| Command | Payload / example |
|---|---|
| `get_status` | `{"type":"get_status"}` → ESP32 replies `{"type":"status","time":<epoch>,"tz_offset":<secs>,"fix":true/false,"brightness":<0-100>,"schedule":[{...}, …]}` |
| `set_schedule` | `{"type":"set_schedule","heats":[...]}` — replaces the whole list (statuses preserved by matching id where possible) |
| `add_heat` | `{"type":"add_heat","round":"1","heat":"3","group":"A","dir":"L","track_open":<epoch>,"track_close":<epoch>,"heat_end":<epoch>}` |
| `update_heat` | same as add_heat + `"id":<n>` |
| `delete_heat` | `{"type":"delete_heat","id":<n>}` |
| `clear_schedule` | `{"type":"clear_schedule"}` |
| `cancel_active` | `{"type":"cancel_active"}` (marks ACTIVE heat CANCELLED) |
| `brightness` | `{"type":"brightness","value":0-100}` (as today) |
| `set_tz_offset` | `{"type":"set_tz_offset","seconds":3600}` (persisted) |
| `set_time` | `{"type":"set_time","epoch":<n>}` — manual fallback when no GPS (not authoritative across reboots) |

Heat object shape (v2): `{"id":1,"round":"1","heat":"3","group":"A","dir":"L","track_open":<epoch>,"track_close":<epoch>,"heat_end":<epoch>,"status":"READY"}`.

Notes:
- Times are **epoch seconds**, interpreted against the ESP32's clock (the
  source of truth). Clients SHOULD read `get_status().time` on connect and
  offset their own epoch computations (iPhone/laptop clocks are usually
  NTP-synced to within 1 s anyway).
- Legacy `clear` (black screen) is kept. Unknown types are ignored (never
  crash; trace line under dbg1).

### 6.6 Backward compatibility with v1 streaming

- Legacy `{"type":"frame",...}` is still accepted: while frames arrive, the
  display shows them (pass-through) exactly as today, so the existing laptop
  console keeps working unmodified.
- Precedence rule (documented): a v1 frame sets the display for
  `NO_SIGNAL_MS` (30 s); when the frame stream stops, the display returns to
  the onboard engine's render. This lets both clients coexist during rollout.
- Later (optional) a `{"type":"mode","value":"onboard"}` command can force
  onboard-only if a rogue streamer is connected.

---

## 7. Laptop console changes (Phase B)

- `NetworkDisplayBackend` gains `send_command(dict)` (already generic `_send`).
- On any schedule change in the console (add/update/delete/clear), push the
  corresponding v2 command; add a one-time "PUSH SCHEDULE" button in SCHEDULE.
- Console can keep its 1 Hz engine running (harmless: frames pass through);
  the eventual goal is to make the console a thin client too (remove streaming)
  after the iPhone app proves the command path.
- SETTINGS tab: add a "clock source" readout (from `get_status`: fix status,
  ESP32 time) so the operator can see GPS health from the PC.

---

## 8. iPhone app (Phase C) — specification

- **Stack:** native SwiftUI, iOS 16+. Networking: `NWConnection` (TCP) or plain
  BSD sockets via a small `AtlasClient` class — newline-delimited JSON, Codable
  structs mirroring protocol v2.
- **Screens:**
  1. **LIVE** — ESP32 link state, current phase, big clock (from `get_status`
     polled every 5 s), brightness slider.
  2. **SCHEDULE** — today's heat list; add/edit heat with date/time pickers
     (converts to epoch using the ESP32's reported time + local timezone);
     delete/swipe; "clear schedule".
  3. **SETTINGS** — host/port (default `192.168.4.1:4001`), timezone offset,
     GPS fix status, link test button.
- **No background mode needed** — commands are fire-and-forget; the display
  runs on. (This is the whole point of the smart-display upgrade.)
- **Distribution:** TestFlight / Ad Hoc with a personal team is fine for the
  owner's own phone (free). For end customers: a $99/yr Apple Developer
  account (Ad Hoc per-device, or App Store review). Document in the plan and
  the manual.
- **WiFi quirk:** iOS shows "no internet" on ATLAS2-CLOCK — user taps
  "Use Without Internet"; cellular data stays available for the phone itself.

---

## 9. Rollout phases & checkpoints (each ends committed + pushed)

| Phase | Work | Checkpoint (definition of done) |
|---|---|---|
| A | Firmware: TimeService + Schedule + Engine + protocol v2 + legacy passthrough + LittleFS + "WAITING FOR TIME" screen | GPS dongle wired; display runs a scripted heat day standalone with NO client connected; serial `dbg1` trace shows correct phase transitions; laptop (v1 mode) still drives it unchanged |
| B | Laptop console: push schedule commands + clock/GPS status in SETTINGS | Console edits a heat → ESP32 schedule updates (verify via `get_status` and display); power-cycle ESP32 → schedule survives |
| C | iPhone app (SwiftUI) | App on the owner's phone joins AP, edits schedule, changes brightness; phone locked → display continues correctly |
| D | Field test + docs | Real venue day; update `docs/USER_MANUAL.md` (+ regenerate PDF via `docs/make_pdf.sh`), STATE.md, PROTOCOL.md, memory bank; commit |

---

## 10. Testing plan

- **State machine equivalence:** the Python `engine.py` is the reference. Write
  `tools/engine_sim.py` that replays scripted scenarios (times, heats) through
  BOTH the Python engine and a compiled port of the C++ engine (compile the
  C++ engine against a PC harness with `g++`) and diffs the state each second.
  (The C++ engine must therefore be written as a pure, platform-free class.)
- **GPS:** bench-test by feeding canned NMEA from a PC serial adapter into the
  ESP32's RX pin; verify parse, fix handling, TZ offset, and the
  WAITING-FOR-TIME boot screen.
- **Persistence:** mutate schedule → reboot → verify via `get_status`.
- **Robustness:** fuzz the TCP/serial port with garbage JSON (already handled
  today — keep the regression test).
- **Regression:** the full 31/12 self-test must still pass unmodified.

---

## 11. Risks & mitigations

| Risk | Mitigation |
|---|---|
| GPS cold start slow (30–60 s) at venue | Module with backup battery (BN-880Q); keep display powered between rounds; boot screen communicates "waiting for time" |
| No GPS fix indoors | Manual `set_time` command + note in the manual; or fall back to the legacy laptop-streaming mode (PC clock) |
| GPS lost mid-day | Last epoch + crystal tick (≈1–2 s/day drift) — fine for a day; status flag shown in console |
| Client clock vs ESP32 clock mismatch when setting heats | Clients offset by `get_status().time`; ESP32 is authoritative |
| Legacy console + new commands conflict | Precedence rule §6.6; mode command if needed |
| Flash wear | Writes only on schedule mutations |
| iOS "no internet" WiFi behaviour | Documented; cellular unaffected |

---

## 12. Files & references

- Firmware: `firmware/atlas2_clock/atlas2_clock.ino` (+ new
  `firmware/atlas2_clock/engine.h`, `timeservice.h`, `schedule.h` headers).
- Reference engine: `src/core/engine.py` (exact rules in §6.3 above).
- Protocol: `firmware/PROTOCOL.md` (extend with v2 after Phase A).
- Manual: `docs/USER_MANUAL.md` → PDF via `docs/make_pdf.sh`.
- State: `firmware/STATE.md`, memory bank (`activeContext.md`, `progress.md`).
- Console: `src/gui/network_display.py`, `src/gui/windows.py`, `src/main.py`.


