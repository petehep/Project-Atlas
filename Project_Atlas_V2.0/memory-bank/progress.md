# Progress — ATLAS V2.0

## Current version: v0.5.0 (hardware bring-up complete, 2026-12-30)

## Version history
| Version | Milestone |
|---|---|
| v0.0.0 | Planning & design docs authored; V1.0 reviewed; board + GPS decided |
| v0.1.0 | ESP32 firmware written, compiled, flashed & running (AP `ATLAS2-CLOCK`) |
| v0.2.0 | PC `NetworkDisplayBackend` + adapted `main.py` + `tools/send_frame.py` |
| v0.3.0 | Operator-console integration (link status, ESP32 host/port, brightness) + `SETUP_OPERATOR_PC.md` + `requirements.txt` |
| v0.4.0 | Fixed `double_buff` crash (flaky AP); DB made local; live TCP link PC→ESP32 verified |
| v0.5.0 | 4-panel HUB75 chain brought up: CLK/LAT swap fixed, D=GPIO10, custom `Atlas2x2Mapping`, 5V/40A PSU, 20M/min_refresh-50/FM6124 tuning, end-to-end frame render verified (USB serial injection); docs: `STATE.md`, `PROTOCOL.md` |

## What works today
- Full display: 4× 64×32 panels (FM6124-family), chained TR→BR→BL→TL, correct
  colours, text, custom virtual mapping (see `firmware/STATE.md` §2).
- End-to-end frame render: JSON frame → firmware → panels (verified via USB
  serial injection; TCP path ready on `192.168.4.1:4001`).
- Minor residual shimmer on pixels adjacent to lit ones — parked as cosmetic.

## Known gaps
- V1.0 console not yet pointed at the ESP32 AP (needs host/port config update).
- GPS time sync (gpsd + chrony) not yet configured on the Linux PC — time
  accuracy is host-owned; frames carry `local_time`.
- Field hardening: enclosure mounting, permanent wiring, external antenna.

## Roadmap
1. [x] Proof of concept: ESP32-S3 → HUB75 panels (test patterns + full frame).
2. [x] Network link: TCP+JSON frame + PC `NetworkDisplayBackend`.
3. [ ] Operator console integration: point V1 console at `ATLAS2-CLOCK` AP.
4. [ ] GPS time sync (gpsd + chrony) on the operator PC.
5. [ ] Field hardening + operator docs.
6. [ ] (Later) iPhone control app (same JSON protocol over TCP 4001).

## Source metrics
- V2.0 firmware: `firmware/atlas2_clock/atlas2_clock.ino` (~300 lines) + `font3x5.h`.
- Documentation: `docs/` + `firmware/STATE.md` + `firmware/PROTOCOL.md` + memory bank.
