# Project Atlas V2.0 — User Manual

Welcome to your **Atlas V2.0 Flightline Clock**. This system shows live race
information — the current time, the heat on track, and the phase timer — on a
large LED display, driven by a small operator console on a PC.

---

## 1. The parts of your system

| Part | What it is |
|---|---|
| **LED display** | 4 LED panels (2×2) in a frame, showing the big clock and timers |
| **Display driver** | A small ESP32 electronics board wired to the back of the display; it creates the WiFi network the console talks to |
| **Operator console** | The program you run on the PC — where you set up the day's heats |
| **GPS receiver** *(optional but recommended)* | Keeps the PC's clock accurate; the display time comes from the PC |

---

## 2. Daily use — quick start

1. **Power on the display** (the 5 V supply for the panels) and make sure the
   ESP32 board is powered (its USB supply). The display runs a short
   self-test (colours, then "ATLAS"), then shows **NO SIGNAL** until the
   console connects.
2. **Boot the PC** and double-click the **Atlas Console** icon on the desktop.
   The console opens, connects to the display automatically, and the display
   changes to the clock screen.
3. **Check the link**: the console's LIVE tab shows **ESP32 LINK: CONNECTED**
   when everything is talking. If it says OFFLINE, see Troubleshooting (§7).

The display now shows:
- the **current time** (big, top row, cyan)
- **WAITING** (grey) until a heat is running
- once a heat runs: the **heat identity** (e.g. `RD1 HT3 GPA ←`), the
  **phase label** (`TRACK OPENS IN`, `ENTER NOW`, `HEAT TIME REMAINING`),
  and the **big phase timer**

---

## 3. Setting up the day's heats (SCHEDULE tab)

1. Open the console and go to the **SCHEDULE** tab.
2. Click **ADD NEW HEAT** and fill in the details for each heat:
   - **Round, Heat, Group** — e.g. Round 1, Heat 3, Group A
   - **Direction** — left or right (shows ← or → on the display)
   - **Track open / Track close / Heat end** — the times for that heat
3. Repeat for every heat of the day. The list shows all heats in time order.
4. **NEW / CLEAR** starts a fresh list.

The console runs the heats automatically: as each scheduled time arrives the
display changes phase by itself:
**WAITING → TRACK OPENS IN → ENTER NOW → HEAT TIME REMAINING → COMPLETED**.
You don't need to touch it during racing — just keep the console running.

---

## 4. LIVE tab

- **ESP32 LINK** — CONNECTED means the PC is talking to the display.
- **Brightness slider** — dims or brightens the display immediately.
  (Indoor venues usually want a lower brightness.)

---

## 5. SETTINGS tab

- **Display host/port** — normally `192.168.4.1` / `4001`. Only change these
  if the supplier tells you to.
- **Auto-boot** — if enabled, the console re-arms itself after a restart.

---

## 6. Time accuracy (important)

The display shows whatever time the **PC** sends it — the display has no clock
of its own. For a race clock this must be right, so the recommended setup keeps
the PC's time accurate with a **GPS receiver** (the PC updates its clock from
the GPS satellites every few seconds, and the display follows automatically).

- If the GPS dongle is connected and the PC time service is running, the
  display time is GPS-accurate to the second.
- If the display time ever looks wrong, check the **PC's clock** first — the
  display is only as accurate as the PC.

---

## 7. Troubleshooting

| Symptom | What to do |
|---|---|
| Display shows **NO SIGNAL** | The console isn't running or isn't connected. Start the console (desktop icon); check the LIVE tab shows CONNECTED. |
| Console says **OFFLINE** | 1) Make sure the display is powered. 2) Check the PC's WiFi is on **ATLAS2-CLOCK** (it connects automatically; see below). 3) Restart the console. |
| PC won't join **ATLAS2-CLOCK** | Move the PC closer to the display, then click the WiFi icon and choose **ATLAS2-CLOCK** (password: `flightline`). |
| Display shows wrong time | The display mirrors the PC clock — fix the PC's time (or check the GPS receiver). |
| Odd flickering pixels / occasional glitch | Normal electrical noise; usually brief and harmless. If persistent, power-cycle the display supply. |
| Display frozen / garbled | Power-cycle the display (off, 5 s, on). If it persists, also restart the PC console. |

**To rejoin the display WiFi manually:** click the network icon in the panel →
**ATLAS2-CLOCK** → connect (password `flightline`). The PC is set up to do this
by itself whenever the display is in range.

---

## 8. Installing the console on a new PC

A USB memory stick installer is included with the system:

1. Plug the stick into the new PC (Linux, XFCE).
2. Browse to the stick and double-click **Atlas Install** (choose *Execute* if
   asked, and enter your password once when prompted).
3. Wait for the "Installation complete" message — the PC installs the console,
   adds the desktop icon, and sets up the WiFi link by itself.

---

## 9. Care of the system

- Keep the display away from moisture; it is intended for sheltered outdoor or
  indoor use.
- Power the display from the supplied 5 V supply only.
- When transporting, unplug the power leads and protect the LED face.
- The console PC and the display talk over WiFi — they need to be within
  roughly 30 m of each other (clear line of sight is best).

---

*Atlas V2.0 — built on the original Project Atlas system, updated 31/12/2026.*
