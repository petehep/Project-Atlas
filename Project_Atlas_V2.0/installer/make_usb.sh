#!/bin/bash
# =====================================================================
# make_usb.sh — prepare a USB stick that installs the Atlas V2.0 console
# ---------------------------------------------------------------------
# Usage:  bash installer/make_usb.sh /media/$USER/MYSTICK
#
# The stick will contain:
#   Atlas Install.desktop   <- double-click on the new PC
#   install_atlas.sh        <- the installer
#   atlas2_project/         <- the whole project (console, tools, docs,
#                              firmware, user manual)
# =====================================================================
set -e

STICK="$1"
if [ -z "$STICK" ] || [ ! -d "$STICK" ]; then
    echo "Usage: $0 /path/to/usb/stick" >&2
    exit 1
fi

PROJ="$(cd "$(dirname "$0")/.." && pwd)"
[ -f "$PROJ/start_atlas.sh" ] || { echo "Project not found at $PROJ" >&2; exit 1; }

echo "==> Preparing USB stick at $STICK ..."
rm -rf "$STICK/atlas2_project" "$STICK/install_atlas.sh" "$STICK/Atlas Install.desktop"

echo "==> Copying project tree ..."
mkdir -p "$STICK/atlas2_project"
rsync -a \
    --exclude '.git' \
    --exclude 'panel_photos' \
    --exclude 'CAD' \
    "$PROJ"/ "$STICK/atlas2_project/"

echo "==> Copying installer files ..."
cp "$PROJ/installer/install_atlas.sh"          "$STICK/install_atlas.sh"
cp "$PROJ/installer/Atlas Install.desktop"     "$STICK/Atlas Install.desktop"
chmod +x "$STICK/install_atlas.sh" "$STICK/Atlas Install.desktop"

sync
echo ""
echo "USB stick ready. On the new PC: plug it in, browse to the stick and"
echo "double-click 'Atlas Install' (right-click -> Execute/Allow run if asked)."
