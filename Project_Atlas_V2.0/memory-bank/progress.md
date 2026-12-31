# Progress — ATLAS V2.0

## Current version: v0.6.0 (deployment-ready, 2026-12-31)

## Version history
| Version | Milestone |
|---|---|
| v0.0.0 | Planning & design docs authored; V1.0 reviewed; board + GPS decided |
| v0.1.0 | ESP32 firmware written, compiled, flashed & running (AP `ATLAS2-CLOCK`) |
| v0.2.0 | PC `NetworkDisplayBackend` + adapted `main.py` + `tools/send_frame.py` |
| v0.3.0 | Operator-console integration (link status, ESP32 host/port, brightness) + `SETUP_OPERATOR_PC.md` + `requirements.txt` |
| v0.4.0 | Fixed `double_buff` crash (flaky AP); DB made local; live TCP link PC→ESP32 verified |
| v0.5.0 | 4-panel HUB75 chain brought up: CLK/LAT swap fixed, D=GPIO10, custom `Atlas2x2Mapping`, 5V/40A PSU, 16MHz tuning, end-to-end verified; docs: `STATE.md`, `PROTOCOL.md` |
| v0.6.0 | Link hardened (TCP listener watchdog, channel 6, setSleep off); NO-SIGNAL wraparound fix; debug trace (dbg1/dbg0, gated on USB host); full-screen layout (scale 3/2/4, band removed); **USB installer** (`installer/make_usb.sh` + double-click install) and **customer manual** (`docs/USER_MANUAL.md`) |

## What works today
- Full display: 4× 64×32 panels (FM6124-family), chained TR→BR→BL→TL, correct
  colours, text, custom virtual mapping (see `firmware/STATE.md` §2).
- Live end-to-end: console → WiFi AP → ESP32 → panels, 1 Hz frame stream,
  clock ticking in sync with the PC (GPS-disciplined on the host).
- Full-screen flightline layout; status band removed per owner.
- One-click start (`start_atlas.sh` + desktop icon) and USB-stick installer
  for fresh Linux/XFCE operator PCs.

## Known gaps
- GPS time sync (gpsd + chrony) on the operator PC — host-side step.
- Field hardening: enclosure mounting, permanent wiring, external antenna;
  optional 1000µF/100nF decoupling at each panel input (see STATE.md §5).
- Residual cosmetic shimmer near lit pixels (parked; leads in STATE.md §5).

## Roadmap
1. [x] Proof of concept: ESP32-S3 → HUB75 panels (test patterns + full frame).
2. [x] Network link: TCP+JSON frame + PC `NetworkDisplayBackend`.
3. [x] Operator console integration: V1 console drives the display over WiFi.
4. [x] USB installer + customer manual for the end customer.
5. [ ] GPS time sync (gpsd + chrony) on the operator PC.
6. [ ] Field hardening + operator docs.
7. [ ] (Later) iPhone control app (same JSON protocol over TCP 4001).

## Source metrics
- V2.0 firmware: `firmware/atlas2_clock/atlas2_clock.ino` (~390 lines) + `font3x5.h`.
- Documentation: `docs/` (incl. `USER_MANUAL.md`), `firmware/STATE.md`,
  `firmware/PROTOCOL.md`, installer bundle, memory bank.
