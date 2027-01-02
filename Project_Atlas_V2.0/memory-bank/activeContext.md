# Active Context — ATLAS V2.0

## Current status (updated 2027-01-02)
- **System restored to usable state: P7 (FM6126A), normal mode, heat ACTIVE.**
- **GND-bond experiment PARKED:** thick ESP32↔PSU GND wire caused horizontal
  shift on parts of the display; removing it restored normal display. Profiles
  P8 (16M CP1), P9 (20M), P10 (10M CP1) added for the retry; test screen now
  draws an alignment grid to pinpoint shifted regions.
- Owner moved on to designing the case (CAD). Debug-to-resume later: **fit the
  74HCT245 level shifter first (the likely root cause — 3.3V into 5V HC245s is
  below spec)**, remove 1000µF caps, reseat ribbons, then retry GND bond +
  profile sweep (P0/P2/P8-P10).
- v0.7.2: shimmer tuning system live — 8+3 drive profiles (NVS + reboot +
  grid test screen), live `tune` (brightness/lat_blanking), sweep tool.
  Owner-judged sweep: **P7 (FM6126A register init) best**, set as default.
- **v0.7.1 (bugfix):** phone webapp heats stopped showing after a power cycle —
  root cause: the ESP32 clock died at reboot (no GPS yet; `set_time` was
  RAM-only) and the onboard engine gates rendering on a valid clock.
  Fix: NVS clock seed (saved every 10 s while valid + on `set_time`), brightness
  persisted, boot-time false "NO SIGNAL" removed, phone webapp gained a
  **SET CLOCK FROM PHONE** button. Flashed + verified over USB serial.
- **State:** HARDWARE BRING-UP COMPLETE. 4× 64×32 HUB75 panels (FM6124-family
  "6124EJ" drivers) chained TR→BR→BL→TL, ESP32-S3 driving, custom virtual
  mapping verified, end-to-end frame render verified (frames injected over USB
  serial; TCP console link next).
- **Display quality:** good. Full white perfect; minor residual shimmer on
  pixels adjacent to lit ones — parked as cosmetic (see leads below).

## What was done 2026-12-30 (hardware bring-up day)
- Wired and debugged the 4-panel chain. Root cause of the original scrambled
  display: **CLK and LAT swapped at the ESP32** (user found it). Also D pin =
  GPIO10 (HUB75 pin 12).
- **Custom virtual mapping** `Atlas2x2Mapping` in the sketch: none of the
  library's CHAIN_* types match this cabling (TR=0, BR=1, BL=2, TL=3; each
  panel displays the LAST 64 px shifted through it → DMA offset (3-idx)*64).
  First version used idx*64 → left/right halves reversed; fixed.
- **Power**: 4 panels need ~12-16 A at full white; the original 5V/6A supply
  caused the shimmer. **5V/40A supply fitted (star wiring)** → white perfect.
- **Tuned**: HZ_20M + min_refresh_rate=50 (~6 colour bits @ ~83 Hz) +
  driver=FM6124 init + brightness 128 + latBlanking(8) = best quality so far.
- Serial debug prints every 5 s: `[MAP]` (virtual→DMA corners) and
  `[STAT]` (clk/depth/trans/refresh).
- Frame protocol documented in `firmware/PROTOCOL.md`; loop() also accepts
  JSON frames over USB serial for testing.

## Next steps / open threads
- [x] Console drives the display live over WiFi (1 Hz frames, clock ticking).
- [x] USB-stick installer (`installer/`) + customer manual (`docs/USER_MANUAL.md` + PDF).
- [ ] **Smart Display upgrade (ATLAS2-PLAN-002)** — owner-approved direction:
      Phase A firmware (onboard engine + GPS time + protocol v2), Phase B
      console push-mode, Phase C iPhone app, Phase D field test.
- [ ] GPS time sync on the Linux operator PC (gpsd + chrony) — interim until
      the plan's onboard-GPS Phase A lands.
- [ ] Field hardening + docs.
- [ ] (If shimmer revisited) thick short ESP32↔PSU GND, 1000µF+100nF at each
      panel input, 3.3V→5V level-shifted HUB75 interface (74HCT245 board).

## Known risks
- Residual adjacent-pixel shimmer (cosmetic; leads above).
- 3.3 V ↔ 5 V HUB75 level margin (74HC245s on the panels).
- WiFi range at field (AP mode / external antenna).
- NO_SIGNAL_MS is 30000 for testing — set 3000 for production streaming.
