# Atlas V2.0 — USB installer

## To prepare the stick (on the development machine)
```bash
bash installer/make_usb.sh /media/$USER/YOUR-STICK
```

## To install on the new Linux PC (XFCE)
1. Plug in the USB stick.
2. Browse to the stick in the file manager.
3. Double-click **"Atlas Install"**.
   - If the file manager asks, choose **Execute** (or right-click → Allow run /
     Run). You may also see a one-time "untrusted launcher" prompt — accept it.
4. A terminal opens and the installer runs. Enter your password when asked
   (once, for the system packages). Everything else is automatic:
   - project installed to `~/Project-Atlas-V2`
   - Python environment created (takes a few minutes)
   - "Atlas Console" launcher added to the desktop
   - WiFi set to connect to the display's `ATLAS2-CLOCK` network automatically
5. When it finishes, press Enter. Done — double-click **Atlas Console** to run.

## Requirements
- Debian/Ubuntu-based Linux (XFCE recommended) with NetworkManager.
- The ESP32 display unit powered on and in WiFi range.
- Internet access during install (to download the Python packages).

## Contents of the stick
- `Atlas Install.desktop` — the double-click installer entry
- `install_atlas.sh` — the installer script
- `atlas2_project/` — the full project: console source, tools, firmware,
  and `docs/USER_MANUAL.md` (the end-user manual)
