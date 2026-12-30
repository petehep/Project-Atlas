# Product Context — ATLAS V2.0

## Why this exists
Competitive F3K glider racing runs many heats per day, each with a precise
track-open / track-close window and a thermalling direction. Pilots need to see
the current heat status and countdowns clearly from 50–100 m. V2.0 delivers that
at a fraction of V1.0's hardware cost by swapping NovaStar cards for an ESP32.

## Problems it solves (relative to V1.0)
- **Cost** — one ESP32-S3 replaces the NovaStar sending + receiving card pair.
- **Simpler field rig** — WiFi instead of HDMI + Ethernet + NovaStar config tooling.
- **Same operator experience** — the V1.0 PySide6 console is reused almost unchanged.

## The two audiences (unchanged)
1. **Operator** — the "Atlas Operator Console" (3-tab PySide6: LIVE / SCHEDULE /
   SETTINGS) on a laptop (Linux recommended, Windows supported).
2. **Pilots / public** — the LED matrix driven by the ESP32, showing only the
   relevant countdown info.

## Working relationship — IMPORTANT
- Peter is direct, casual, and technical. Swearing is normal; don't be precious.
- **Do not write code without showing him the plan first** (current stage is
  planning only).
- **Ask before assuming** — if files look wrong or missing, ask.
- He values things that *work* over elegant theory.
- If you break something, own it immediately and fix it cleanly — no excuses.

## Domain terminology
- **Heat** — a single race round with a schedule entry.
- **Track open / close** — the pilot insertion window.
- **Heat end** — when the heat is over.
- **Thermalling direction** — LEFT / RIGHT.
- **Armed** — display showing an upcoming/active heat.
- **Phases** — TRACK OPENS IN → ENTER NOW → HEAT TIME REMAINING → COMPLETED.
