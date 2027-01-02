# Project Atlas V2.0 — Firmware State (updated 30/12)

## 1. What works
- **Hardware**: ESP32-S3 Dev Module + 4× 64×32 HUB75 P3/P4 panels (FM6124-family
  "6124EJ" driver chips, 2× 74HC245 buffers per panel, 1/16 scan).
- **Chain** (front view): ESP32 → **TR → BR → BL → TL** (daisy via JOUT→JIN).
- **Wiring** (ESP32 GPIO ↔ HUB75): R1=4, G1=5, B1=6, GND=4/16, R2=7, G2=15,
  B2=16, E=9 (unused), A=18, B=8, C=3, D=10, CLK=41, LAT=40, OE=2.
  ⚠ CLK and LAT were wired swapped at the ESP32 until 30/12 — that was the
  original root cause of "all panels show the same image".
- **Firmware**: `atlas2_clock.ino` — solid colours, chain-shift, text, and the
  custom 2×2 virtual mapping all verified working.
- **Library**: ESP32_HUB75_LED_MATRIX_PANEL_DMA_Display v3.1.3
  (Arduino/libraries). Board FQBN: `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,CDCOnBoot=cdc`.

## 2. Custom virtual mapping (important — do not lose this)
The library's built-in CHAIN_* types do NOT match this cabling. Custom policy in
the sketch (`Atlas2x2Mapping`, ScanPolicyTraits<1,1> with `CHAIN_NONE`):

```
col = virt_x / 64;  row = virt_y / 32;
idx = (col == 1) ? row : (3 - row);   // physical chain index: TR=0, BR=1, BL=2, TL=3
off = (3 - idx) * 64;                 // a panel at chain idx displays the LAST 64 px
                                      // shifted through it = DMA px (3-idx)*64..+63
dma  = (off + (virt_x % 64), virt_y % 32)
```
Verified `[MAP]`: TL(0,0)->(0,0), TR(127,0)->(255,0), BL(0,63)->(64,31), BR(127,63)->(191,31).
First version had `idx*64` instead of `(3-idx)*64` → left/right halves reversed.

## 3. Current config (setup()) — FINAL BRING-UP STATE (30/12)
- makeDMAConfig(64, 32, PANEL_ROWS=2, PANEL_COLS=2) → chain_length=4
- double_buff=true, clkphase=false
- i2sspeed = **HZ_15M** (16 MHz actual — FINAL. 22.8 MHz (HZ_20M) corrupts the
  downstream panels: bottom half shifted/smeared. 10 MHz = stable but shimmer.
  16 MHz = best stability/quality compromise.)
- min_refresh_rate = 50 → trans=2 → ~6 effective colour bits @ ~83 Hz
- driver = **FM6124** (REG1/REG2 init; slight ghosting improvement on 6124EJ chips)
- gpio.d = 10 (wiring confirmed). E left unassigned.
- setBrightness8(128), setLatBlanking(8)
- WiFi AP enabled (`ATLAS2-CLOCK` / `flightline`, TCP 4001)
- NO_SIGNAL_MS = 30000 (testing; set 3000 for production console streaming)
- loop() also accepts JSON frames over USB serial (same protocol as TCP) —
  handy for injecting test frames without WiFi.

## 4. Self-test sequence (runs at boot)
1. Solids: RED, GREEN, BLUE, WHITE (2 s each) — pass.
2. Mapping validation (6 s): YELLOW dot @TL, CYAN @TR, MAGENTA @BL, ORANGE @BR
   + green "ATLAS" (scale 2) straddling both seams — pass.
3. Idle: cyan "--:--:--", red "NO SIGNAL", dim red band at bottom (intended).
Serial debug in loop() every 5 s: `[MAP] ...` and `[STAT] clk= depth= trans= refresh=`.

## 5. OPEN ISSUE — image shimmer ("pixels partially on/off")
Symptom: whole display looks shaky, pixels flicker; content correct.
Timeline of experiments:
| Change | Result |
|---|---|
| Baseline: FM6124 driver init ON, 10M, WiFi ON | very shaky |
| Removed FM6124 init (SHIFTREG) | a bit worse |
| 8 MHz | just as bad |
| WiFi disabled, 10M | a bit better, still noticeable |
| 20 MHz | worse |
| About Time firmware (known-good, chain=1, 10M, 68Hz/7bit) on these 4 panels | still very shaky |

Stage history: 1 panel = clean, 2 panels = "perfect", 4 panels = shimmer.
**Conclusion: firmware-independent; correlates with panel count.**

`[STAT]` for 4 panels @10M: depth=8, trans=3 (~5 effective bits), refresh=71 Hz
(About Time @1 panel: 7 bits, ~68 Hz — so schedule alone is not the cause).

### Status 30/12 evening — RESOLVED at 16 MHz (final)
- 5V/40A PSU fitted (star wiring) → white screen PERFECT; shimmer much reduced.
- HZ_15M (16 MHz) + min_refresh 50 + FM6124 init = **most stable display yet**
  (owner confirmed). 22.8 MHz was too fast for the 4-panel chain → downstream
  (bottom) panels shifted/smeared. 10 MHz was stable but shimmered more.
- Very occasional glitch remains — suspected mains switching noise. Mitigation:
  1000µF low-ESR electrolytic + 100nF ceramic AT EACH PANEL's power input
  (star wiring makes this easy), plus a thick short GND from ESP32 GND to PSU
  GND. Optionally 5.0-5.1V trim check at a panel under full white.

### Secondary hypotheses (if power checks out)
- Inter-panel cable quality (hand-wired): try short IDC ribbons.
- 6124EJ register init variants (tried both ON/OFF — minor effect).

## 6. Next steps / roadmap notes (owner input 30/12)
- **Console connection**: PC joins AP `ATLAS2-CLOCK` (pw `flightline`) and
  streams newline-delimited JSON frames to TCP `192.168.4.1:4001`.
  Protocol in `PROTOCOL.md`. V1.0 console (`src/`) needs its host/port updated
  to the ESP32 AP.
- **TIME ACCURACY (owner requirement — important)**: the display shows whatever
  `local_time` the console sends. Accuracy is owned by the HOST. Atlas V1 method
  to be reused: GPS receiver (BU-353N5) → host PC clock updated every few
  seconds (gpsd+chrony on Linux / NMEATime2 on Windows) → frames carry accurate
  time. The ESP32 firmware intentionally needs no RTC/GPS of its own.
- **iPhone app idea (owner, for later)**: investigate an iOS control app for
  the screen (would talk to the same TCP:4001 JSON protocol — feasible).
- **Production settings to revisit**: NO_SIGNAL_MS 30000→3000; possibly
  BRIGHTNESS trim; WiFi coexistence tuning if shimmer returns.
- **Shimmer follow-up leads** (if revisited): see §5 residual notes.

## 9. Smart display upgrade (NEXT MAJOR WORK — planned 31/12)
- **Plan:** `docs/ATLAS2-PLAN-002_SmartDisplay_Upgrade.md` — move the schedule
  engine + clock INTO the ESP32 (GPS module on UART), so the display runs
  standalone and the laptop/iPhone become thin command clients (protocol v2).
- ESP32-S3 assessed as easily capable (see plan §3). Phases A–D with
  checkpoints; Phase A = firmware (TimeService/Schedule/Engine/v2 protocol +
  legacy passthrough), Phase B = console push-mode, Phase C = iPhone app,
  Phase D = field test + docs.
- Customer manual: `docs/USER_MANUAL.md` + PDF (`docs/USER_MANUAL.pdf`,
  regenerated with `docs/make_pdf.sh`).

## 8. Deployment (31/12)
- **USB installer**: `installer/make_usb.sh <stick>` builds a stick; on the
  new Linux/XFCE PC, double-click **Atlas Install** on the stick → installs
  the console to `~/Project-Atlas-V2`, creates the venv, the desktop launcher,
  and the ATLAS2-CLOCK WiFi profile (auto-connect, priority 100).
- **Customer manual**: `docs/USER_MANUAL.md` (daily use, scheduling, LIVE,
  time accuracy/GPS, troubleshooting, care).
- `start_atlas.sh` is now path-portable (derives its own directory) so the
  installed copy works from `~/Project-Atlas-V2`.
- Layout (31/12): time scale-3 top, heat/label scale-2 middle, timer scale-4
  bottom; status band removed.

## 10. Driver profile system (1/1/2027 — shimmer sweep)

The HUB75 driver settings that are baked in at `begin()` (i2sspeed, clkphase,
min_refresh_rate, driver, latch blanking preset) are now **profiles** in the
sketch: `{"type":"set_profile","n":0-7}` saves the choice to NVS and reboots.
Each profile boot in test mode shows a static **PROFILE TEST / JUDGE SHIMMER**
screen (engine paused); `{"type":"test_end"}` returns to normal. Live knobs
without a reboot: `{"type":"tune","brightness":N}` and
`{"type":"tune","lat_blanking":N}` (blanking applies on the next redraw).

| Profile | Settings | Notes |
|---|---|---|
| P0 | 16M, R50, CP0, LAT8, FM6124 | 30/12 known-best |
| P1 | 16M, R100, CP0, LAT8, FM6124 | higher refresh, fewer colour bits |
| P2 | 16M, R50, **CP1**, LAT8, FM6124 | inverted clock phase |
| P3 | 16M, R50, CP0, **LAT16**, FM6124 | longer latch blanking |
| P4 | 16M, R50, CP0, LAT8, SHIFTREG | no register init |
| P5 | 10M, R50, CP0, LAT8, FM6124 | slower clock |
| P6 | 8M, R50, CP0, LAT8, FM6124 | slowest clock |
| P7 | 16M, R50, CP0, LAT8, **FM6126A** | **WINNER (owner-judged sweep 1/1/2027)** |
| P8 | 16M, R50, **CP1**, LAT8, FM6126A | inverted phase + winner driver (added after GND bond 2/1) |
| P9 | **20M**, R50, CP0, LAT8, FM6126A | faster clock — retest now the grounding is better |
| P10 | 10M, R50, **CP1**, LAT8, FM6126A | slow clock + inverted phase |

- **Winner: P7 (FM6126A register init)** — shimmer reduced but not eliminated;
  now the sketch default and stored in NVS on this board.
- **GND-bond experiment (2/1/2027, PARKED):** a thick ESP32 GND → 5V PSU GND
  bond caused parts of the display to shift horizontally (unreadable) — the
  changed return path moved the signal edges; CP1 (P8) helped some regions but
  not all. **Removing the bond restored normal display.** When retried: remove
  the 1000µF panel caps first, reseat ribbons, route the bond away from the
  HUB75 ribbon, then re-judge P0/P2/P8–P10. New profiles for that day:
  P8 (16M CP1 FM6126A), P9 (20M FM6126A), P10 (10M CP1 FM6126A). The test
  screen now draws an alignment grid (16px lines, bright seam lines, corner
  dots) to pinpoint shifted regions.
- **Root-cause lead (2/1/2027): the 74HCT245 level shifter is NOT yet fitted.**
  The panels' onboard buffers are 74HC245 @ 5V (VIH ≈ 3.5V) but the ESP32
  drives them with 3.3V — below spec, near-zero noise margin. Owner will fit
  the 74HCT245 board next (ATLAS2-PLAN-001 §9 / techContext). After fitting:
  re-run the profile sweep — the winner may move (P9/20M and the GND-bond
  retry may now behave), and the shimmer should be largely gone.
- **Remaining shimmer is expected to be physical**: the 1000µF electrolytics
  added 1/1 made it worse (lead inductance / anti-resonance) — remove them or
  keep only the 100nF; run a thick short GND from the ESP32 GND to the 5V PSU
  GND; check 5.0–5.1V at a panel under full white.
- Re-run the sweep (`tools/sweep_profiles.py`) after any physical change — the
  winner may move (e.g. P0/P2 could overtake P7 once grounding is fixed).
- Sweep tool: `python3 tools/sweep_profiles.py --hold 18`.

## 7. Flashing procedure (board on USB)

```
arduino-cli compile --fqbn 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,CDCOnBoot=cdc' \
  /media/nas/Projects/project_atlas/Project_Atlas_V2.0/firmware/atlas2_clock
BUILD=$(ls -dt ~/.cache/arduino/sketches/*/ | head -1)   # check it contains atlas2_clock.ino.bin!
PORT=$(ls /dev/ttyACM* | head -1)
esptool (~/.arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool) --chip esp32s3 --port $PORT \
  --baud 921600 --before usb-reset --after watchdog-reset write-flash -z --flash-mode keep \
  --flash-freq keep --flash-size keep 0x0 $BUILD/atlas2_clock.ino.bootloader.bin \
  0x8000 $BUILD/atlas2_clock.ino.partitions.bin \
  0xe000 ~/.arduino15/packages/esp32/hardware/esp32/3.3.12/tools/partitions/boot_app0.bin \
  0x10000 $BUILD/atlas2_clock.ino.bin
```
- Serial: `stty -F /dev/ttyACM0 115200 raw -echo; cat /dev/ttyACM0` ([STAT]/[MAP] every 5 s;
  boot log is lost on USB re-enumeration — rely on the periodic prints).
- About Time reference build (single-panel word clock) lives in
  ~/Arduino/About_Time_HW_Test (chain=1, d=10, clkphase=false, double_buff, latBlanking(8)).
