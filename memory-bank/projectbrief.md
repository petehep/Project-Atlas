# Project Brief — ATLAS (Master Flightline Clock)

## Identity
- **Project name:** Project ATLAS (internal development codename)
- **Product name:** Master Flightline Clock
- **Owner / Author:** Peter ("petehep") Lochhead Hepburn — Adelaide, South Australia
- **Repository:** `petehep/project_atlas` (GitHub)
- **Canonical location:** `/Volumes/SSD_NAS/Projects/project_atlas/` on macOS (network share `SSD_NAS`, host `linix-1`); mounted as `/mnt/ssd_nas/Projects/project_atlas/` on the Linux dev PC. (A backup copy is retained at `~/project_atlas/` on the Mac — not canonical.)

## What it is
ATLAS is a mission-critical timing and display system for **competitive F3K model
glider racing** (Southern Soaring League). It manages race heats by driving a
large public-facing display (LED matrix or monitor) so pilots can see timing from
a distance (50–100 m).

It presents a **6-row display** that walks pilots through each heat:
1. Local time
2. Heat number + thermalling direction
3. Planned open/close window
4. Phase label (e.g. "TRACK OPENS IN" / "ENTER NOW" / "HEAT TIME REMAINING")
5. Large primary countdown timer
6. Status colour band (colour-coded by phase)

## Core capabilities
- Real-time race timing (synced to host PC clock)
- Automatic heat scheduling / arming (arms 15 min before track open)
- Pilot insertion window management (track open / close / heat end)
- Phase countdown management with colour-coded states
- Dual-display operator + public interface
- Deterministic, state-based operation
- SQLite persistence (auto-resume across restarts)
- Event/heat management (add, edit, delete, cancel)

## Project goals (from README)
- Reliability
- Simplicity
- Maintainability
- Expandability
- Deterministic behaviour

## Deployment context
- Standalone "appliance" at a flying field, visible to pilots at distance.
- **Development machine (current):** a **Linux PC** (VS Code + Cline) working on
  the project via the `SSD_NAS` network share.
- **Original development/test machine:** Apple **Mac Mini M4** (macOS), user
  `petehep` — now a secondary machine; its `~/project_atlas/` is a backup copy.
- **Production / execution machine:** a **Windows PC** — the software is built
  and tested on the dev machine, but will be **installed and run on Windows** in the field.
- **Target deployment hardware:** Windows PC (Intel NUC) driving physical LED
  panels via HDMI → NovaStar TB40 → HUB75 (P10 panels).
- Currently a software **simulator** renders the LED matrix on screen; physical
  hardware integration is a future milestone.
