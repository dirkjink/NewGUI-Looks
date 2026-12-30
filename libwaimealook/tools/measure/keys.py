# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Gives the X server the keys that Waimea's actions name, and stays: the server
forgets them with its last client. It has no keys by itself, and Waimea leaves
out all actions with keys it does not know, also those of the mouse. For Python
2.3."""

import socket
import struct
import time

FIRST = 100
ALT, CONTROL, SHIFT = range(FIRST, FIRST + 3)
# Alt, Control, Shift, Tab, Escape, Return, the arrows, space, F1-F4, F10
KEYS = [0xFFE9, 0xFFE3, 0xFFE1, 0xFF09, 0xFF1B, 0xFF0D, 0xFF52, 0xFF54, 0xFF51,
        0xFF53, 0x20, 0xFFBE, 0xFFBF, 0xFFC0, 0xFFC1, 0xFFC7]

line = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
line.connect("/tmp/.X11-unix/X7")
line.send(struct.pack("<BxHHHHxx", ord("l"), 11, 0, 0, 0))
# ChangeKeyboardMapping, a symbol for each key
line.send(struct.pack("<BBHBBxx", 100, len(KEYS), 2 + len(KEYS), FIRST, 1) +
          "".join([struct.pack("<I", key) for key in KEYS]))
# SetModifierMapping: Shift, Lock, Control and the five others, a key for each
line.send(struct.pack("<BBH8B", 118, 1, 3, SHIFT, 0, CONTROL, ALT, 0, 0, 0, 0))
time.sleep(3600)
