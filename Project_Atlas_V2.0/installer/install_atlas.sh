#!/bin/bash
# =====================================================================
# Project Atlas V2.0 — operator console installer (run from the USB stick)
# ---------------------------------------------------------------------
# Double-click "Atlas Install.desktop" on the stick (or run this script in a
# terminal). Installs everything needed on a fresh Debian/Ubuntu-based Linux
# PC (XFCE tested):
#   1. system packages (python3, venv, wmctrl, network-manager tools)
#   2. the project tree  ->  ~/Project-Atlas-V2
#   3. a Python venv with PySide6 + pydantic  ->  ~/.venvs/atlas2
#   4. a desktop launcher "Atlas Console"
#   5. the ATLAS2-CLOCK WiFi profile (auto-connect, high priority)
# =====================================================================
set -u

SRC_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJ_SRC="$SRC_DIR/atlas2_project"   # bundled project tree on the stick
DEST_DIR="$HOME/Project-Atlas-V2"
VENV="$HOME/.venvs/atlas2"

say()  { echo "==> $*"; }
fail() { echo "ERROR: $*" >&2; exit 1; }

[ -d "$PROJ_SRC" ] || fail "Project folder not found next to this installer (expected $PROJ_SRC)."

# 1) System packages (sudo password prompt expected)
say "Installing system packages (you may be asked for your password)..."
sudo apt-get update -y || fail "apt-get update failed"
sudo apt-get install -y python3 python3-venv wmctrl network-manager || \
    fail "apt-get install failed"

# 2) Project tree
say "Installing the project to $DEST_DIR ..."
rm -rf "$DEST_DIR"
mkdir -p "$DEST_DIR"
cp -r "$PROJ_SRC"/. "$DEST_DIR"/
chmod +x "$DEST_DIR/start_atlas.sh" "$DEST_DIR/run_atlas.sh" 2>/dev/null || true

# 3) Python environment + dependencies
say "Creating the Python environment (this takes a few minutes)..."
rm -rf "$VENV"
python3 -m venv "$VENV" || fail "venv creation failed"
"$VENV/bin/pip" install --upgrade pip >/dev/null 2>&1
"$VENV/bin/pip" install -r "$DEST_DIR/requirements.txt" || fail "pip install failed"

# 4) Desktop launcher
say "Creating the desktop launcher..."
mkdir -p "$HOME/Desktop"
cat > "$HOME/Desktop/Atlas Console.desktop" << EOF
[Desktop Entry]
Type=Application
Name=Atlas Console
Comment=Project Atlas V2.0 operator console
Exec=$DEST_DIR/start_atlas.sh
Icon=utilities-terminal
Terminal=false
Categories=Utility;
EOF
chmod +x "$HOME/Desktop/Atlas Console.desktop"
gio set "$HOME/Desktop/Atlas Console.desktop" metadata::trusted true 2>/dev/null || true

# 5) WiFi profile for the display's AP (user-scoped, no sudo needed)
say "Configuring the WiFi link to the display..."
nmcli con delete ATLAS2-CLOCK 2>/dev/null || true
nmcli con add type wifi con-name ATLAS2-CLOCK ssid ATLAS2-CLOCK || \
    fail "nmcli: could not create the ATLAS2-CLOCK connection"
nmcli con modify ATLAS2-CLOCK wifi-sec.key-mgmt wpa-psk \
      wifi-sec.psk flightline
nmcli con modify ATLAS2-CLOCK connection.autoconnect yes \
      connection.autoconnect-priority 100
nmcli con modify ATLAS2-CLOCK 802-11-wireless.powersave 2
nmcli con up ATLAS2-CLOCK 2>/dev/null || \
    say "Display not in range yet — the PC will connect automatically when it is."

say ""
say "============================================================="
say " Installation complete!"
say "  Project:      $DEST_DIR"
say "  Start:        double-click the 'Atlas Console' desktop icon"
say "  WiFi:         this PC connects to ATLAS2-CLOCK automatically"
say "  User manual:  $DEST_DIR/docs/USER_MANUAL.md"
say "============================================================="
read -p "Press Enter to close this window."
