#!/bin/bash
# =====================================================================
# Project Atlas V2.0 — one-click start
# ---------------------------------------------------------------------
# 1) Ensures the PC is on the ESP32's WiFi AP (ATLAS2-CLOCK).
# 2) Starts the operator console (single instance).
# 3) Brings its window to the front.
#
# NOTE (temporary): the ATLAS2-CLOCK WiFi profile has autoconnect-priority
# 100 so the PC rejoins the display network automatically. Remove that
# setting once the project is settled:
#     nmcli con mod ATLAS2-CLOCK connection.autoconnect-priority 0
# =====================================================================
set -u

# Locate the project directory from this script's own path (portable: works
# from the NAS share, a local copy, or the installed ~/Project-Atlas-V2).
DIR="$(cd "$(dirname "$0")" && pwd)"

# 1) WiFi — join the ESP32 AP if not already on it
if ! nmcli -t -f NAME con show --active | grep -q '^ATLAS2-CLOCK:'; then
    nmcli dev wifi connect ATLAS2-CLOCK password flightline || true
fi

# 2) Operator console — single instance
if pgrep -f 'src/main.py' > /dev/null 2>&1; then
    echo "Operator console already running."
else
    cd "$DIR" || exit 1
    nohup ~/.venvs/atlas2/bin/python src/main.py > /tmp/atlas_console.log 2>&1 &
    echo "Operator console started."
fi

# 3) Bring the console window to the front
sleep 6
wmctrl -a 'Atlas Operator Console' 2>/dev/null || true
