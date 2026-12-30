# Tech Context — ATLAS

## Stack
| Concern | Choice |
|---------|--------|
| Language | Python |
| GUI / event loop | PySide6 (Qt6) — 6.11.1 |
| Data models | Pydantic 2.x |
| Persistence | **raw `sqlite3`** (SQLAlchemy is in requirements but *unused* in code) |
| Fonts / LED glyphs | Custom 5×7 bitmap font (`gui/fonts.py`) |
| Config | SQLite `settings` table (authoritative); legacy JSON vestigial |
| VCS | Git / GitHub (`petehep/Project-Atlas`) |

## Project location (canonical — moved to NAS Dec 2026)
- **macOS:** `/Volumes/SSD_NAS/Projects/project_atlas/` (SMB share `SSD_NAS` on `linix-1`)
- **Linux dev PC:** `/mnt/ssd_nas/Projects/project_atlas/` (same share; see `handoff.md` at the share root)
- The old Mac path `~/project_atlas/` is now a **backup copy only**. The code is
  path-portable (`__file__`-relative), so no code changes were needed for the move.

## Development vs deployment environment — IMPORTANT
- **Created & tested on:** Apple **Mac Mini M4** (macOS), user `petehep`.
- **Developed on (current):** a **Linux PC** (VS Code + Cline) working on the
  project through the `SSD_NAS` network share (see "Project location" above).
- **Installed & executed on:** a **Windows PC** in the field.
- Treat all as first-class: anything added on Linux/Mac (dev) must also run on
  Windows (production). Watch cross-platform concerns — absolute vs relative
  paths, path separators, line endings (CRLF vs LF), Qt platform plugins, and
  launcher scripts (`run_atlas.sh` vs `run_atlas.bat`/`.ps1`).

## Python version — RESOLVED (was ambiguous)
- **Current interpreter: Python 3.13.18**, managed by **`uv`** (not Homebrew).
- History: README said 3.13, handover said 3.12, an old `.venv` was built on
  Homebrew Python 3.14. **Homebrew was later removed from the Mac**, which left
  `.venv/bin/python3` as a dangling symlink and broke the app.
- **Fix (done 2026-10-28):** rebuilt the venv with uv at 3.13.18.
- `requirements.txt` pins `PySide6==6.11.1` (abi3 wheels work across versions).
- Windows wheels cached are `cp312` (3.12).

## Rebuilding the venv (if it breaks again)
**macOS** (`uv` is installed at `~/.local/bin/uv`; it auto-downloads CPython):
```bash
cd /Volumes/SSD_NAS/Projects/project_atlas
rm -rf .venv
uv venv .venv --python 3.13
uv pip install --python .venv/bin/python -r requirements.txt
```
**Linux:**
```bash
cd /mnt/ssd_nas/Projects/project_atlas
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
```

## Dependencies (`requirements.txt`)
- `PySide6`, `PySide6_Addons`, `PySide6_Essentials`, `shiboken6` == 6.11.1
- `pydantic` 2.13.4, `pydantic_core` 2.46.4
- `SQLAlchemy` 2.0.51 (present but not currently imported)
- `typing_extensions`, `typing-inspection`, `annotated-types`

## Running the app
- **macOS:** `./run_atlas.sh` — `cd`s to project root, activates `.venv`, sets
  `PYTHONPATH=.../src`, resolves the Qt platform plugin path, sets
  `QT_QPA_PLATFORM=cocoa`, then runs `python3 src/main.py`.
- **Windows:** `windows/run_atlas.bat` (double-click) or `windows/run_atlas.ps1`.
  Offline wheel cache lives in `windows/windows_packages/`.
- `src/main.py` forces **Fusion** style for cross-platform consistency.

## Setting up on a second machine
The project now lives on the **`SSD_NAS` network share**, so any machine that
mounts the share works on the same copy — no per-machine clone is needed.

- **macOS:** mount `SSD_NAS` → `/Volumes/SSD_NAS/Projects/project_atlas`
- **Linux:** mount `SSD_NAS` → `/mnt/ssd_nas/Projects/project_atlas`
  (see `handoff.md` at the share root for the fstab/automount recipe)

To set up a fresh machine from scratch (or when the share is unavailable), clone
from GitHub and rebuild the venv:
```bash
git clone https://github.com/petehep/Project-Atlas.git
cd Project-Atlas
# macOS
uv venv .venv --python 3.13
uv pip install --python .venv/bin/python -r requirements.txt
# Linux
python3 -m venv .venv && .venv/bin/pip install -r requirements.txt
```
(Install `uv` first if needed: `curl -LsSf https://astral.sh/uv/install.sh | sh`.)

**Per-machine, NOT on the share (redo on each machine):**
1. **Cline API key (DeepSeek)** — macOS Keychain / Linux SecretStorage; paste once in Cline.
2. **`.venv`** — gitignored + not on the share; rebuild per machine (paths are platform-specific).
3. **`data/atlas.db`** — runtime data; a fresh DB is auto-created on first launch.
4. **Desktop launcher `ATLAS.app`** — macOS-only, created manually; recreate it, or run `./run_atlas.sh`.

The **memory bank** (`memory-bank/`) is committed to the repo, so it travels with
the code.

## Environment constraints / gotchas
1. **iCloud corrupts PySide6.** Do NOT keep the project (or `.venv`) under
   `~/Documents`, `~/Desktop`, or `~/Downloads`. iCloud creates conflicted
   `.dylib` copies (e.g. `libqcocoa 2.dylib`) and strips permissions, causing
   `qt.qpa.plugin: Could not find ... "cocoa"` / `Abort trap: 6`. The project was
   moved to `~/project_atlas/` (July 2026) and then to the `SSD_NAS` share
   (Dec 2026) to escape iCloud. **Never move it back under iCloud.**
2. **venv symlinks are path-specific** — moving the project requires rebuilding
   `.venv` (`rm -rf .venv && python3 -m venv .venv && pip install -r requirements.txt`).
3. `.venv/`, `__pycache__/`, `.DS_Store`, `.vscode/`, `*.log`, `*.db-journal`,
   `.agent/` are gitignored.
4. `data/atlas.db` is runtime-created; deleting it resets settings + heats.
5. Cross-platform DB path is `__file__`-relative (not CWD-relative).

## Hardware (planned / target)
- **Brain:** Intel NUC (Windows).
- **Public display path:** HDMI → NovaStar TB40 → HUB75 → P10 panels
  (64×32 = 4 panels, 2 wide × 2 tall). `AtlasHDMIOutput` renders a frameless
  64×32 px window for the TB40 to capture.
- **Power:** 200 Ah Lithium + DC-DC converters.
- CAD/STL files for the physical clock enclosure live in `3D Print Files/`.

## Workflow notes
- **User-provided images/screenshots** live in **`/Users/petehep/images/`** (`~/images`).
  When the owner says "I'll put images in petehep/images", look there first.
