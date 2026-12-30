# Project Brief — ATLAS V2.0 (ESP32 LED Driver Edition)

## Identity
- **Project name:** Project Atlas V2.0
- **Product name:** Master Flightline Clock (unchanged)
- **Owner / Author:** Peter ("petehep") Lochhead Hepburn — Adelaide, South Australia
- **Parent project:** Project Atlas (V1.0) — `project_atlas/`
- **Canonical location:** `/media/nas/Projects/project_atlas/Project_Atlas_V2.0/`
  (network share `SSD_NAS`, host `linix-1`; mounted at `/media/nas` on this Linux PC)

## What it is
The same product as V1.0 — a mission-critical timing/display system for
competitive **F3K model glider racing** (Southern Soaring League) — re-created to
drive the public LED matrix with an **ESP32** instead of expensive NovaStar
sending + receiving cards.

## Why a V2.0 exists
The V1.0 public-display path (PC → HDMI → NovaStar TB40 sending card → Ethernet →
receiving card → HUB75 → P10 panels) is very expensive. V2.0 replaces both
NovaStar cards with **one ESP32-S3** that receives the display state over WiFi
and drives the panels over HUB75 directly.

## The 6-row public display (unchanged from V1.0)
1. Local time
2. Heat number + thermalling direction
3. Planned open/close window
4. Phase label (TRACK OPENS IN / ENTER NOW / HEAT TIME REMAINING)
5. Large primary countdown timer
6. Status colour band (colour-coded by phase)

## Core capabilities (unchanged from V1.0)
- Real-time race timing (GPS-disciplined PC clock)
- Automatic heat scheduling / arming (arms 15 min before track open)
- Pilot insertion window management (track open / close / heat end)
- Phase countdown with colour-coded states
- Dual-display: operator console (laptop) + public display (ESP32 + LED matrix)
- Deterministic, state-based operation
- SQLite persistence (auto-resume across restarts)

## Goals
- Reliability, simplicity, maintainability, expandability, deterministic behaviour
- **Dramatically lower hardware cost** vs V1.0 (NovaStar)
