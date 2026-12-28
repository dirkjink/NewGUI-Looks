#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Writes settings of AROS that make its screen that of an Amiga.

Usage: prefs.py <directory of the settings>

The screen has 640 x 512 pixels in four colors, and menus look as those of
Workbench 3 instead of raised as AROS has them by default.
"""

import pathlib
import struct
import sys

PAL_HIGH_LACED = 0x29004  # the ID of the screen's mode
KEYS = b"NMVB"  # with which one changes screens and windows


def chunk(name, content):
    padding = b"\0" * (len(content) % 2)
    return name + struct.pack(">I", len(content)) + content + padding


def settings(name, content):
    """An IFF file as the programs in Prefs write it."""
    body = b"PREF" + chunk(b"PRHD", bytes(6)) + chunk(name, bytes(16) + content)
    return b"FORM" + struct.pack(">I", len(body)) + body


def main():
    directory = pathlib.Path(sys.argv[1])
    directory.mkdir(parents=True, exist_ok=True)
    # width, height, planes for four colors, scrolls with the mouse
    screen = struct.pack(">IHHHH", PAL_HIGH_LACED, 640, 512, 2, 1)
    (directory / "screenmode.prefs").write_bytes(settings(b"SCRM", screen))
    # times, flags without the one for raised menus, keys, no gamma, snapping
    control = struct.pack(">HhI4sHHH", 50, 0, 4, KEYS, 0, 2, 2)
    (directory / "icontrol.prefs").write_bytes(settings(b"ICTL", control))


if __name__ == "__main__":
    main()
