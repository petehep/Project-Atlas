# Progress — ATLAS V2.0

## Current version: v0.7.2 (drive-profile tuning system, 2027-01-01)

## Version history
| Version | Milestone |
|---|---|
| v0.0.0 | Planning & design docs authored; V1.0 reviewed; board + GPS decided |
| v0.1.0 | ESP32 firmware written, compiled, flashed & running (AP `ATLAS2-CLOCK`) |
| v0.2.0 | PC `NetworkDisplayBackend` + adapted `main.py` + `tools/send_frame.py` |
| v0.3.0 | Operator-console integration (link status, ESP32 host/port, brightness) + `SETUP_OPERATOR_PC.md` + `requirements.txt` |
| v0.4.0 | Fixed `double_buff` crash (flaky AP); DB made local; live TCP link PC→ESP32 verified |
| v0.5.0 | 4-panel HUB75 chain brought up: CLK/LAT swap fixed, D=GPIO10, custom `Atlas2x2Mapping`, 5V/40A PSU, 16MHz tuning, end-to-end verified; docs: `STATE.md`, `PROTOCOL.md` |
| v0.6.0 | Link hardened (TCP listener watchdog, channel 6, setSleep off); NO-SIGNAL wraparound fix; debug trace; full-screen layout; **USB installer** + **customer manual (PDF)** |
| v0.7.0 | **Smart display**: onboard engine + GPS time service + schedule persistence + protocol v2 (Phase A); console push-mode + ESP32 status (Phase B); **phone control page served by the ESP32** — no hosting/app store — verified on the bench (Phase C Route A) |
| v0.7.1 | **Bugfix**: after a power cycle the clock was dead (no GPS yet; `set_time` was RAM-only) so added heats never rendered. NVS clock seed (saved every 10 s + on `set_time`), brightness persisted, boot false-"NO SIGNAL" removed, phone webapp **SET CLOCK FROM PHONE** button. Flashed + verified (engine re-activates heats; clock survives simulated power cycle; HTTP phone path tested) |
| v0.7.2 | **Shimmer tuning**: 8 driver profiles (`set_profile` NVS+reboot, static JUDGE SHIMMER test screen), live `tune` knobs (brightness, latch blanking), `tools/sweep_profiles.py`. Owner-judged sweep: **P7 (FM6126A) wins**; caps at panel inputs made shimmer worse → physical fixes next (remove electrolytics, ESP32↔PSU GND bond, 5.0-5.1V trim) |

## What works today
- Display runs standalone from its onboard schedule (no PC needed).
- Control surfaces: laptop console (v2 push + legacy passthrough), phone web
  app (`192.168.4.1` over the ATLAS2-CLOCK AP, Add to Home Screen).
- GPS time: firmware ready and tested with set_time fallback; hardware (BN-220
  on GPIO 11/12) ordered, due in ~2 weeks.

## Known gaps
- GPS hardware wiring + real-fix field check (when the modules arrive).
- Field hardening: enclosure mounting, permanent wiring, external antenna;
  optional 1000µF/100nF decoupling at each panel input (see STATE.md §5).
- Residual cosmetic shimmer near lit pixels (parked; leads in STATE.md §5).

## Roadmap
1. [x] Proof of concept: ESP32-S3 → HUB75 panels (test patterns + full frame).
2. [x] Network link: TCP+JSON frame + PC `NetworkDisplayBackend`.
3. [x] Operator console integration: V1 console drives the display over WiFi.
4. [x] USB installer + customer manual for the end customer.
5. [x] Smart display upgrade Phases A+B+C (onboard engine, GPS service, phone control).
6. [ ] GPS module wiring + field verification (owner has ordered BN-220s).
7. [ ] Field hardening + docs update after first real event (Phase D).

## Source metrics
- V2.0 firmware: `firmware/atlas2_clock/atlas2_clock.ino` (~700 lines) +
  `engine.h` / `timeservice.h` / `schedule.h` + `font3x5.h`.
- Documentation: `docs/` (incl. `USER_MANUAL.md`/PDF, `ATLAS2-PLAN-002`),
  `firmware/STATE.md`, `firmware/PROTOCOL.md`, installer bundle, memory bank.
