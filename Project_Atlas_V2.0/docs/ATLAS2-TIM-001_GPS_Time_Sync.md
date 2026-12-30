# ATLAS2-TIM-001: GPS Time Sync Strategy

| Field | Detail |
|---|---|
| Document ID | ATLAS2-TIM-001 |
| Version | 1.0 |
| Date | 2026-12-27 |
| Status | Recommendation |

---

## 1. The receiver

The project already owns a **GlobalSat BU-353N5** USB GPS receiver:

- **Chipset:** Prolific PL2303 (USB-serial).
- **Protocol:** NMEA 0183 (sentences incl. `$GPRMC`, `$GPGGA`).
- **Baud:** 4800 (8-N-1) — some units also accept 9600.
- **Output:** time-of-day + date, but **no PPS (pulse-per-second) pin** on the
  USB puck (NMEA-only timing).

The existing `GPS Software/` folder contains the Windows drivers (PL2303) and
**NMEATime2** installer — the current V1.0 Windows time-sync approach.

---

## 2. Requirement

Keep the operator PC's clock accurate enough for a **1-second-resolution**
flightline clock. NMEA-only timing (typically **tens of milliseconds** accuracy
once locked) comfortably exceeds this requirement — millisecond-level PPS is a
nice-to-have, not a necessity here.

---

## 3. Linux approach (RECOMMENDED)

The BU-353N5 is fully supported on Linux by the in-kernel `pl2303` driver; it
appears as `/dev/ttyUSB0` (or `/dev/ttyACM0` on some kernels). Two standard,
repo-installable packages do the rest:

```bash
sudo apt-get install gpsd gpsd-clients chrony
```

### 3.1 gpsd (reads the NMEA stream)

```bash
# Start gpsd bound to the receiver
sudo systemctl enable --now gpsd
# Configure the device (Debian/Ubuntu) in /etc/default/gpsd:
#   START_DAEMON="true"
#   DEVICES="/dev/ttyUSB0"
#   USBAUTO="false"
#   GPSD_OPTIONS="-n"
```

Verify with `gpsmon` or `cgps` (shows satellite lock, time, position).

### 3.2 chrony (disciplines the system clock from gpsd)

Add to `/etc/chrony/chrony.conf`:

```
# NMEA time via gpsd's shared-memory segment
refclock SHM 0 offset 0.5 delay 0.2 refid NMEA
```

Restart `chrony` and check `chronyc sources` / `chronyc tracking`.

> **Note:** `SHM 0` = gpsd's shared-memory NMEA feed. For the (optional) PPS
> refinement you would use `refclock SHM 1 refid PPS` — but the BU-353N5 exposes
> no PPS, so `SHM 0` alone is correct here.

### 3.3 Why this is sufficient

- NMEA time via `gpsd`+`chrony` keeps the clock within ~±0.25 s worst-case and
  typically far better — invisible on a display that updates once per second.
- `chrony` also tolerates GPS dropouts (it holds a disciplined offset), unlike a
  naive "set clock from NMEA" script.

---

## 4. Windows approach (fallback)

The already-owned **NMEATime2** service (per `GPS Software/GPS Receiver
Instructions.pdf`) does the same job:

- Install PL2303 driver → note the COM port (e.g. `COM3`).
- NMEATime2 → Settings → Port = COM port, Baud = 4800.
- Disable Windows "Set time automatically" so GPS is authoritative.

Works today (it's the V1.0 method), but ties the system to a Windows-only tool.

---

## 5. Verdict

| Platform | Method | Verdict |
|---|---|---|
| **Linux** | `gpsd` + `chrony` (SHM 0) | ✅ **Viable — recommended** |
| Windows | NMEATime2 | ✅ Viable (already owned) |

**Answer to the owner's question:** Yes — Linux **can** use your existing
BU-353N5 GPS receiver to continuously set the exact time, using standard
`gpsd` + `chrony`. Therefore a **Linux operator PC is the recommended choice**;
Windows remains a supported fallback via NMEATime2.
