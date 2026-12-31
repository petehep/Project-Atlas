"""
Project Atlas V2.0 — NetworkDisplayBackend.

Streams ``AtlasDisplayModel`` snapshots to the ESP32 LED driver over WiFi/TCP.

The ESP32 (firmware/atlas2_clock) listens for newline-delimited JSON on TCP
port 4001 (its soft-AP is 192.168.4.1). This backend implements the same
interface as the V1.0 display backends so it can be wired to the engine's
``model_updated`` / ``brightness_changed`` signals without other changes:

    * update_model(model)   -> send a "frame" JSON line (1 Hz)
    * set_brightness(value) -> send a "brightness" JSON line
    * clear()               -> send a "clear" JSON line
"""

import json
import socket


class NetworkDisplayBackend:
    def __init__(self, host="192.168.4.1", port=4001):
        self.host = host
        self.port = port
        self._sock = None
        self._seq = 0

    # -- connection ---------------------------------------------------------
    def connect(self):
        if self._sock is not None:
            return True
        try:
            self._sock = socket.create_connection((self.host, self.port), timeout=3.0)
            self._sock.settimeout(1.0)
            return True
        except OSError:
            self._sock = None
            return False

    def disconnect(self):
        if self._sock is not None:
            try:
                self._sock.close()
            except OSError:
                pass
            self._sock = None

    def is_connected(self):
        """True if the TCP socket to the ESP32 is currently open."""
        return self._sock is not None

    # -- send ---------------------------------------------------------------
    def _send(self, obj):
        if not self.connect():
            return False
        try:
            line = json.dumps(obj) + "\n"
            self._sock.sendall(line.encode("utf-8"))
            return True
        except OSError:
            self.disconnect()
            return False

    # -- protocol v2 (Phase B, ATLAS2-PLAN-002 §7) --------------------------
    def send_command(self, obj):
        """Send a protocol v2 command (fire-and-forget)."""
        return self._send(obj)

    def get_status(self, timeout=3.0):
        """Send get_status and return the parsed status dict (or None)."""
        if not self.connect():
            return None
        try:
            self._sock.sendall(b'{"type":"get_status"}\n')
            self._sock.settimeout(timeout)
            data = b""
            while b"\n" not in data:
                chunk = self._sock.recv(4096)
                if not chunk:
                    break
                data += chunk
            self._sock.settimeout(1.0)
            line = data.split(b"\n", 1)[0].strip()
            return json.loads(line) if line else None
        except (OSError, ValueError):
            self.disconnect()
            return None

    # -- display backend interface ------------------------------------------
    def update_model(self, model):
        """Serialise an AtlasDisplayModel into the ESP32 frame format."""
        d = str(model.thermalling_dir or "").strip().upper()
        if d.startswith("L"):
            dirch = "L"
        elif d.startswith("R"):
            dirch = "R"
        else:
            dirch = "-"

        self._seq += 1
        frame = {
            "type": "frame",
            "seq": self._seq,
            "local_time": model.local_time,
            "round": model.round_number,
            "heat": model.heat_number,
            "group": model.group_letter,
            "dir": dirch,
            "label": model.primary_timer_label,
            "timer": model.primary_timer,
            "timer_color": model.primary_timer_color,
            "band_color": model.band_color,
            "armed": bool(model.is_armed),
        }
        self._send(frame)

    def set_brightness(self, value):
        self._send({"type": "brightness", "value": int(value)})

    def clear(self):
        self._send({"type": "clear"})
