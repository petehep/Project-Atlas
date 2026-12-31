# ESP32 firmware backups

## What's here
- `esp32_region_0_0x20000.bin` — read from the chip: bootloader + partition
  table + NVS + otadata (the only data not reproducible from git).
- `v0.6.0_app.bin`, `v0.6.0_bootloader.bin`, `v0.6.0_partitions.bin` — the
  exact v0.6.0 binaries that were flashed (from the Arduino build cache;
  identical to building the `d725e98` commit).
- Note: full 16 MB reads are NOT possible on this PC — the USB link dies at
  exactly 348 KB of continuous transfer. The 128 KB region + git-built bins
  fully cover rollback.

## Restore (exact rollback to v0.6.0)

```bash
~/.arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool \
  --chip esp32s3 --port /dev/ttyACM0 --baud 921600 \
  --before usb-reset --after watchdog-reset write-flash -z \
  --flash-mode keep --flash-freq keep --flash-size keep \
  0x0      v0.6.0_bootloader.bin \
  0x8000   v0.6.0_partitions.bin \
  0xe000   ~/.arduino15/packages/esp32/hardware/esp32/3.3.12/tools/partitions/boot_app0.bin \
  0x10000  v0.6.0_app.bin
```

(Or simply rebuild + flash the `d725e98` git commit — same result. The
region file preserves NVS/WiFi calibration if it ever needs restoring too:
`write-flash 0x0 esp32_region_0_0x20000.bin` first, then the 4 bins above.)

## Taking a new backup

```bash
~/.arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool \
  --chip esp32s3 --port /dev/ttyACM0 --baud 921600 \
  --before usb-reset --after watchdog-reset \
  read_flash 0 0x20000 esp32_region_0_0x20000.bin
```

(The `.bin` files are gitignored — they stay local.)
