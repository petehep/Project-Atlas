#!/usr/bin/env python3
"""Sweep drive profiles on the Atlas V2.0 ESP32 over USB serial (shimmer hunt).

Usage:
    python3 tools/sweep_profiles.py [--profiles 0,1,2,3,4,5,6,7] [--hold 12]

For each profile: sends {"type":"set_profile","n":N} (the board reboots into
that driver config and shows the static PROFILE TEST judging screen), waits
for boot, fetches the [PROFILE]/[STAT] lines via "?", then holds the screen
for judging before moving on.

After the sweep the board stays on the last profile in test mode. Finish with:
    {"type":"set_profile","n":<best>}   then   {"type":"test_end"}
"""
import argparse
import glob
import json
import os
import sys
import time


def open_port():
    for p in glob.glob("/dev/ttyACM*"):
        try:
            fd = os.open(p, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
            return fd, p
        except OSError:
            continue
    return None, None


def setraw(fd):
    try:
        import tty
        tty.setraw(fd)
    except Exception:
        pass


def send(fd, obj):
    os.write(fd, (json.dumps(obj) + "\n").encode())


def drain(fd, seconds):
    out = b""
    deadline = time.time() + seconds
    while time.time() < deadline:
        try:
            c = os.read(fd, 4096)
            if c:
                out += c
            else:
                time.sleep(0.2)
        except BlockingIOError:
            time.sleep(0.2)
    return out.decode(errors="replace").strip()


def main():
    ap = argparse.ArgumentParser(description="Sweep Atlas V2.0 drive profiles")
    ap.add_argument("--profiles", default="0,1,2,3,4,5,6,7,8,9,10")
    ap.add_argument("--hold", type=float, default=12.0,
                    help="seconds to judge each profile's test screen")
    args = ap.parse_args()
    profiles = [int(x) for x in args.profiles.split(",") if x.strip() != ""]

    for n in profiles:
        fd, port = open_port()
        if fd is None:
            print(f"[!] no serial port for profile {n} — is the board on USB?")
            sys.exit(1)
        print(f"=== profile {n}: set_profile -> reboot ===", flush=True)
        send(fd, {"type": "set_profile", "n": n})
        os.close(fd)
        time.sleep(14)  # boot + self-test (8 s) + settle

        fd, port = open_port()
        if fd is None:
            print(f"[!] port lost after reboot for profile {n}", flush=True)
            continue
        setraw(fd)
        send(fd, "?")
        print(drain(fd, 4), flush=True)
        print(f"--- judging window: {args.hold:.0f}s ---", flush=True)
        time.sleep(max(0.0, args.hold - 4))
        os.close(fd)

    print("=== sweep done — board is on the last profile in test mode. ===")
    print('    finish with {"type":"set_profile","n":<best>} then {"type":"test_end"}')


if __name__ == "__main__":
    main()
