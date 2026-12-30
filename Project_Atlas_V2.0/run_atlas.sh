#!/bin/bash
# Project Atlas V2.0 — operator console launcher (Linux).
#
# Uses the machine-local venv at ~/.venvs/atlas2 (created with `uv`). The SQLite
# DB is also machine-local (~/.local/share/atlas2/atlas.db) because SQLite
# locking does not work over the SMB share the source tree lives on.

cd "$(dirname "$0")"
export PYTHONPATH="$(pwd)/src"

VENV="$HOME/.venvs/atlas2/bin/python"
if [ -x "$VENV" ]; then
    exec "$VENV" src/main.py "$@"
else
    echo "Venv not found at $VENV"
    echo "Run:  uv venv ~/.venvs/atlas2 && uv pip install -r requirements.txt"
    exit 1
fi
