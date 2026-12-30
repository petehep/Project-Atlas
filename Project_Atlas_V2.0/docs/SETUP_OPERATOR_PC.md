# Project Atlas V2.0 — Operator PC Setup Guide

The operator console (PySide6) runs on a **Linux PC** and drives the ESP32 LED
driver over WiFi. The ESP32 broadcasts a soft-AP **`ATLAS2-CLOCK`** (password
`flightline`) and listens for newline-delimited JSON on **TCP port 4001** at
**192.168.4.1**.

---

## 1. Connect to the ESP32

Join the WiFi network **`ATLAS2-CLOCK`** (password `flightline`) from the
operator PC. (The ESP32 must be powered and running its firmware — see
`firmware/FLASHING.md`.)

---

## 2. Install Python dependencies

Use **uv** (self-contained, no `sudo`/`pip` needed):

```bash
# one-time: install uv
curl -LsSf https://astral.sh/uv/install.sh | sh
export PATH="$HOME/.local/bin:$PATH"

cd Project_Atlas_V2.0
uv venv ~/.venvs/atlas2
uv pip install --python ~/.venvs/atlas2/bin/python -r requirements.txt
```

`requirements.txt` = `PySide6` + `pydantic` (V2.0 drops the V1.0 `SQLAlchemy`
dependency — persistence uses the standard-library `sqlite3`).

> **Note:** the SQLite database is **local** (`~/.local/share/atlas2/atlas.db`),
> not next to the source — SQLite file locking fails over the SMB/CIFS share.
> Override the location with the `ATLAS_DB_PATH` environment variable.

---

## 3. Run the operator console

```bash
cd Project_Atlas_V2.0
./run_atlas.sh
```

This launches the 3-tab console (LIVE / SCHEDULE / SETTINGS). The LIVE tab shows
**"ESP32 LINK: CONNECTED/OFFLINE"** so you can see the WiFi link at a glance.

---

## 4. Quick test without the console

To fire a demo frame at the display (no PySide6 needed):

```bash
python3 tools/send_frame.py 192.168.4.1 4001
```

It streams a sample heat frame once a second (Ctrl+C to stop).

---

## Notes

- **Timing / scheduling** is reused from V1.0 (`src/core/engine.py`) — identical
  phase logic (WAITING → TRACK OPENS IN → ENTER NOW → HEAT TIME REMAINING →
  COMPLETED).
- **Brightness** slider sends `{"type":"brightness","value":N}` live to the ESP32.
- **ESP32 Host/Port** are stored in the SQLite `settings` table and take effect
  on restart (defaults `192.168.4.1` / `4001`).
- **GPS time sync** (gpsd + chrony) is a separate step — see
  `docs/ATLAS2-TIM-001_GPS_Time_Sync.md`.
