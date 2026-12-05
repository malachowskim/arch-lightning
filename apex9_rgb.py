#!/usr/bin/env python3
from contextlib import closing
import sys
import hid

VID = 0x1038
PID = 0x1634
INTERFACE = 1

KEYS = [
    *range(0x04, 0x28),                         # A-Z, 1-0
    *range(0x29, 0x31),                         # Esc, Backspace, Tab, Space, -, =, [, ]
    *range(0x33, 0x46),                         # ;, ', `, ,, ., /, CapsLock, F1-F12
    *range(0x49, 0x53),                         # Ins, Home, PgUp, Del, End, PgDn, Arrows
    0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE7,   # Modifiers
    0xF0,                                       # SteelSeries Fn key
    0x28, 0x31, 0xE6,                           # Enter, \, Right Alt
]

def open_interface():
    for dev in hid.enumerate(VID, PID):
        if dev["interface_number"] == INTERFACE:
            d = hid.device()
            d.open_path(dev["path"])
            return d
    raise RuntimeError(f"Apex 9 TKL interface {INTERFACE} not found")

def set_solid_color(r: int, g: int, b: int):
    # 1-byte Report ID (0x00) + 512-byte Feature Report payload
    payload = bytearray(1 + 512)
    payload[0] = 0x00  # Report ID -> wValue 0x0300
    payload[1] = 0x40  # Direct RGB opcode
    payload[2] = len(KEYS)  # 0x54 (84 keys)

    offset = 3
    for key in KEYS:
        payload[offset : offset + 4] = bytes((key, r, g, b))
        offset += 4

    with closing(open_interface()) as d:
        written = d.send_feature_report(payload)
        if written < 0:
            raise OSError(f"send_feature_report failed: {d.error()}")

def release_to_onboard():
    # 1-byte Report ID (0x00) + 64-byte Output Report payload
    payload = bytearray(1 + 64)
    payload[0] = 0x00  # Report ID -> wValue 0x0200
    payload[1] = 0x41  # Release direct mode

    with closing(open_interface()) as d:
        written = d.write(payload)
        if written < 0:
            raise OSError(f"write failed: {d.error()}")

if __name__ == "__main__":
    if len(sys.argv) == 2 and sys.argv[1] == "--reset":
        release_to_onboard()
        print("Released back to onboard lighting.")
    elif len(sys.argv) == 2 and len(sys.argv[1].lstrip("#")) == 6:
        hex_color = sys.argv[1].lstrip("#")
        r, g, b = (int(hex_color[i : i + 2], 16) for i in (0, 2, 4))
        set_solid_color(r, g, b)
        print(f"Applied #{hex_color.upper()}.")
    else:
        print("Usage: python apex9_rgb.py <RRGGBB> | --reset")