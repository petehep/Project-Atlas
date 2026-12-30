# ATLAS2-HW-001: ESP32 Board Selection

| Field | Detail |
|---|---|
| Document ID | ATLAS2-HW-001 |
| Version | 1.0 |
| Date | 2026-12-27 |
| Status | Recommendation |

---

## 1. Candidates

The owner has three boards on hand:

| Board | CPU | Cores | SRAM | Flash | PSRAM | Native USB | WiFi |
|---|---|---|---|---|---|---|---|
| **ESP32-S3** | Xtensa LX7 @ 240 MHz | 2 | 512 KB | up to 16 MB | up to 8 MB (usually present on dev boards) | ✅ | 2.4 GHz |
| **ESP32-WROOM-32D** | Xtensa LX6 @ 240 MHz | 2 | 520 KB | 4 MB | ❌ (module) | ❌ (USB-UART bridge) | 2.4 GHz |
| **ESP32-C3** | RISC-V @ 160 MHz | 1 | 400 KB | 4 MB | ❌ | ✅ | 2.4 GHz |

---

## 2. What the job needs

The ESP32 must, simultaneously:

1. **Drive a HUB75 LED matrix** — bit-bang ~13+ GPIO lines (R1 G1 B1 R2 G2 B2 +
   A/B/C/D row address + CLK + LAT + OE) with precise, interrupt-safe timing via
   DMA/I2S. This is CPU- and memory-intensive.
2. **Run a WiFi stack** — maintain a TCP connection to the operator PC.
3. **Parse JSON** and render a 6-row display every second.

The HUB75 driving is the hard constraint. The established ESP32 matrix libraries
(`ESP32-HUB75-MatrixPanel-I2S-DMA`, `SmartMatrix`) are written for the **dual-core
Xtensa ESP32/ESP32-S3** and rely on the I2S/parallel peripherals + DMA they provide.

---

## 3. Evaluation

### 3.1 ESP32-S3 — ✅ RECOMMENDED

- **Best-in-class for this job.** Dual-core, 240 MHz, and (on most dev boards)
  **8 MB PSRAM** — plenty of headroom for the framebuffer *plus* the WiFi stack.
- **Native USB** — flashes and shows serial debug without an external UART chip.
- **Full support** in `ESP32-HUB75-MatrixPanel-I2S-DMA` (dedicated S3 support
  exists) — it is the modern, actively-maintained target.
- Extra RAM/CPU makes the JSON parsing + WiFi + rendering trivial at 1 Hz.

### 3.2 ESP32-WROOM-32D — 🟡 Acceptable fallback / spare

- The classic ESP32 that the HUB75 matrix libraries were originally built on, so
  it **will work**.
- But: **no PSRAM** and only 4 MB flash → tighter memory budget; **no native USB**
  → needs an external USB-UART for flashing/serial.
- Fine as a **spare/test unit** or for a future second display.

### 3.3 ESP32-C3 — ❌ NOT suitable

- **Single-core RISC-V** and only ~400 KB SRAM — the matrix DMA libraries are
  **not supported** on the C3, and it lacks both the cores and the GPIO/parallel
  capability for a clean HUB75 interface.
- Use it for something else (a small sensor node, a remote control, etc.).

---

## 4. Verdict

| Priority | Board | Role |
|---|---|---|
| 1 (primary) | **ESP32-S3** | Drives the 64×32 HUB75 LED matrix |
| 2 (spare) | ESP32-WROOM-32D | Backup / second display / bench testing |
| — (excluded) | ESP32-C3 | Not used for HUB75 |

**Use the ESP32-S3 you already own.** It is the strongest of the three for this
application and costs you nothing extra.

---

## 5. Wiring notes (relevant to board choice)

- **One ESP32 drives all four panels.** The panels chain together (panel→panel→
  panel→panel) via HUB75 ribbon; the ESP32 addresses the whole 64×32 chain as one
  matrix. You do **not** need one board per panel.
- ESP32 GPIO is **3.3 V**; many P10 panels expect **5 V** signalling. Plan a
  **74HCT245** level shifter between the ESP32 and the first panel for reliability
  (especially on CLK/LAT/OE).
- Power the **panels from a dedicated 5 V supply**, never from the ESP32 regulator.
- The S3's PSRAM matters most if the display is later enlarged (e.g. 128×64),
  where the framebuffer grows — another reason to standardise on the S3.
