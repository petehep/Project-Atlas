# Tech Context — ATLAS V2.0

## Stack
| Concern | Choice |
|---|---|
| PC language / GUI | Python + PySide6 6.11.1 (reused from V1.0) |
| Data models | Pydantic 2.x (reused) |
| Persistence | raw `sqlite3` (reused) |
| Fonts | 5×7 + 3×5 bitmap (reused; 3×5 ported to firmware) |
| Network (PC↔ESP32) | WiFi, newline-delimited JSON over TCP |
| ESP32 firmware | Arduino on PlatformIO |
| HUB75 driver | `ESP32_HUB75_LED_MATRIX_PANEL_DMA_Display` v3.1.3 (mrcodetastic; S3 uses LCD_CAM + GDMA) |
| ESP32 JSON | `ArduinoJson` |
| Time source | gpsd + chrony (Linux) / NMEATime2 (Windows) |

## Board
- **Primary:** ESP32-S3 (dual-core Xtensa LX7, native USB-Serial/JTAG).
- Confirmed: **8 MB embedded PSRAM**, 16 MB flash, 40 MHz crystal, rev v0.2.
- Spare: ESP32-WROOM-32D. **Excluded:** ESP32-C3 (not HUB75-capable).

## Hardware target (validated 2026-12-30)
- **4× 64×32 HUB75 panels** (FM6124-family "6124EJ" drivers + 2× 74HC245 per
  panel, 1/16 scan) in a 2×2 grid → **128×64 display**.
- Chain (front view): ESP32 → **TR → BR → BL → TL** (JOUT→JIN daisy).
- ESP32 GPIO ↔ HUB75: R1=4, G1=5, B1=6, R2=7, G2=15, B2=16, A=18, B=8, C=3,
  D=10, CLK=41, LAT=40, OE=2. (⚠ CLK/LAT were swapped at the ESP32 until
  2026-12-30 — that was the original scrambled-display root cause.)
- **Virtual mapping is CUSTOM** (`Atlas2x2Mapping` in the sketch): the library's
  CHAIN_* types do not fit this cabling — see `firmware/STATE.md` §2.
- Power: panels are 5 V, ~3-4 A each at full white → **5V/40A PSU, star wiring**
  (a 6 A supply caused shimmer). 3.3 V ESP32 drives the panel 74HC245s directly
  (works; a 74HCT245 level-shifter board is a future hardening option).
- Firmware tuning: HZ_20M, min_refresh_rate=50, driver=FM6124,
  double_buff=true, latBlanking(8), brightness 128.

## Location & separation
- V1.0: `/media/nas/Projects/project_atlas/` (do not modify).
- V2.0: `/media/nas/Projects/project_atlas/Project_Atlas_V2.0/` (all new work).
- The share is mounted at `/media/nas` on this Linux PC (SMB `SSD_NAS`, host `linix-1`).
- **SQLite DB is LOCAL, not on the share** — `~/.local/share/atlas2/atlas.db`
  (SQLite file locking fails over SMB/CIFS). Override via `ATLAS_DB_PATH`.
- **Venv is machine-local** — `~/.venvs/atlas2` (created with `uv`; pip/ensurepip
  are absent on this machine).

## Environment gotchas (carried from V1.0)
- Keep `.venv` per-machine; never commit it or put it under iCloud/OneDrive.
- Windows wheels for PySide6 are `cp312` (Python 3.12).
- The V1.0 `requirements.txt` pins PySide6==6.11.1, SQLAlchemy (unused), pydantic.

## Running V1.0 (reference, if adapting)
- Linux: `python3 -m venv .venv && .venv/bin/pip install -r requirements.txt`
  then `python3 src/main.py` (with `PYTHONPATH=src`).
- Windows: `windows/run_atlas.bat` / `.ps1`.

## ESP32 flashing (arduino-cli, native-USB)
- FQBN: `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,CDCOnBoot=cdc`.
- Reset: `--before usb-reset --after watchdog-reset` proven all day 2026-12-30
  (soft-reset also works). See `firmware/STATE.md` §7 / `firmware/FLASHING.md`.
- Serial debug: sketch prints `[MAP]` + `[STAT]` every 5 s; the boot log is
  lost on USB re-enumeration, so rely on those. JSON frames can be injected
  over the same serial port for testing.
- `double_buff = true` works fine with `VirtualMatrixPanel_T` on library
  v3.1.3 (the old crash note applied to an earlier library).
