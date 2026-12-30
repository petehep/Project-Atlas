# Firmware — Flashing the ESP32-S3

## Board (confirmed 2026-12-27)
- ESP32-S3 (QFN56, rev v0.2), dual-core Xtensa LX7 @ 240 MHz
- **8 MB embedded PSRAM** (OPI), 16 MB flash
- **Native USB (USB-Serial/JTAG)** — NOT a UART bridge
- 40 MHz crystal, MAC `dc:da:0c:14:8e:54`
- Port: `/dev/ttyACM0`

## FQBN (matches the board exactly)
```
esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,CDCOnBoot=cdc
```

## ⚠️ Critical: reset method
This board is **native USB**, so the ESP32 core's default upload reset
(`--before default-reset --after hard-reset`, i.e. RTS/DTR toggle) **does not
reset it**. Use the native-USB reset instead:

| Step | Flag |
|---|---|
| Enter bootloader (before flashing) | `--before usb-reset` |
| Exit bootloader (run the app) | `--after watchdog-reset` (proven 2026-12-30; `--after soft-reset` also works) |

If a flash leaves the board stuck in download mode (by-id shows
`USB_JTAG_serial_debug_unit`), recover with:

```bash
~/.arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool \
  --chip esp32s3 --port /dev/ttyACM0 \
  --before usb-reset --after watchdog-reset read-mac
```

## Compile
```bash
arduino-cli compile --fqbn 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,CDCOnBoot=cdc' \
  '/media/nas/Projects/project_atlas/Project_Atlas_V2.0/firmware/atlas2_clock'
```

## Flash (reliable, native-USB reset)
```bash
# 1. Compile (above), then find the latest build dir:
BUILD=$(ls -dt ~/.cache/arduino/sketches/*/ | head -1)

# 2. Flash the four images with the native-USB reset:
~/.arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool \
  --chip esp32s3 --port /dev/ttyACM0 --baud 921600 \
  --before usb-reset --after soft-reset write-flash -z \
  --flash-mode keep --flash-freq keep --flash-size keep \
  0x0      "$BUILD/atlas2_clock.ino.bootloader.bin" \
  0x8000   "$BUILD/atlas2_clock.ino.partitions.bin" \
  0xe000   ~/.arduino15/packages/esp32/hardware/esp32/3.3.12/tools/partitions/boot_app0.bin \
  0x10000  "$BUILD/atlas2_clock.ino.bin"
```

## Verify
After flashing, confirm the WiFi AP `ATLAS2-CLOCK` appears:
```bash
nmcli -f SSID,BSSID,CHAN dev wifi list | grep -i ATLAS
```
The firmware boots → runs the self-test → starts the AP → listens on TCP 4001.

## Serial debug
- `stty -F /dev/ttyACM0 115200 raw -echo; cat /dev/ttyACM0` — the sketch prints
  `[MAP]` (virtual→DMA corner mapping) and `[STAT]` (clock/depth/transition/
  refresh) every 5 s. The boot log is lost on USB re-enumeration — rely on the
  periodic prints.
- JSON frames can be injected over the same serial port for testing:
  `printf '{"type":"frame",...}\n' > /dev/ttyACM0` (see `PROTOCOL.md`).
