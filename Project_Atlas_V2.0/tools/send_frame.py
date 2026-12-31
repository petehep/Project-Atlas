#!/usr/bin/env python3
"""
Project Atlas V2.0 — ESP32 test sender.

Connects to the ESP32 over TCP and streams a sample flightline frame once a
second, so you can verify the LED display without the full operator console.

Usage:
    python3 tools/send_frame.py [host] [port]

Defaults: host=192.168.4.1 (the ESP32 soft-AP), port=4001.
"""

import json
import socket
import sys
import time


def send(sock, obj):
    sock.sendall((json.dumps(obj) + "\n").encode("utf-8"))


def main():
    host = sys.argv[1] if len(sys.argv) > 1 else "192.168.4.1"
    port = int(sys.argv[2]) if len(sys.argv) > 2 else 4001

    sock = socket.create_connection((host, port), timeout=15.0)
    sock.settimeout(1.0)
    print(f"Connected to {host}:{port}")

    # A couple of control messages first.
    send(sock, {"type": "brightness", "value": 80})
    time.sleep(0.2)
    send(sock, {"type": "frame", "seq": 1, "local_time": "13:04:05",
                "round": "1", "heat": "3", "group": "A", "dir": "L",
                "label": "ENTER NOW", "timer": "03:21",
                "timer_color": "#00FF00", "band_color": "#004400",
                "armed": True})
    print("Streaming a demo heat frame every second (Ctrl+C to stop).")

    seq = 1
    try:
        while True:
            time.sleep(1.0)
            seq += 1
            send(sock, {"type": "frame", "seq": seq,
                        "local_time": time.strftime("%H:%M:%S"),
                        "round": "1", "heat": "3", "group": "A", "dir": "R",
                        "label": "HEAT TIME REMAINING", "timer": "02:59",
                        "timer_color": "#FF0000", "band_color": "#440000",
                        "armed": True})
    except KeyboardInterrupt:
        print("\nStopped.")
    finally:
        send(sock, {"type": "clear"})
        sock.close()


if __name__ == "__main__":
    main()
