#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints parts of the pictures run.sh has taken, a character for each pixel.

Usage: report.py <directory of the pictures>

Below each part stand the colors its characters mean, in the order in which they
appear. "x4" after a row stands for four rows like it. Needs Pillow.
"""

import itertools
import pathlib
import string
import sys

from PIL import Image

# The most colors a part has; the others are "?"
SIGNS = ".#" + string.ascii_letters + string.digits + "+*-=/%&@$!"

# name, picture, left, top, width, height
PARTS = [
    ("window, left", "plain", 418, 38, 40, 24),
    ("window, right", "plain", 664, 38, 60, 24),
    ("window, below left", "plain", 418, 206, 40, 12),
    ("window, below right", "plain", 684, 206, 40, 12),
    ("window behind, left", "plain", 38, 38, 40, 24),
    ("window behind, right", "plain", 284, 38, 60, 24),
    ("window behind, below", "plain", 304, 206, 40, 12),
    ("button stick, under the mouse", "hover-window-stick", 421, 41, 18, 18),
    ("button stick, pressed", "press-window-stick", 421, 41, 18, 18),
    ("button minimize, under the mouse", "hover-window-minimize", 669, 41, 18, 18),
    ("button minimize, pressed", "press-window-minimize", 669, 41, 18, 18),
    ("button zoom, under the mouse", "hover-window-zoom", 686, 41, 18, 18),
    ("button zoom, pressed", "press-window-zoom", 686, 41, 18, 18),
    ("button close, under the mouse", "hover-window-close", 703, 41, 18, 18),
    ("button close, pressed", "press-window-close", 703, 41, 18, 18),
    ("bar, arrows", "plain", 206, 680, 42, 20),
    ("bar, previous pressed", "press-bar-previous", 206, 680, 42, 20),
    ("bar, next pressed", "press-bar-next", 206, 680, 42, 20),
    ("menu, left", "menu-item-2", 638, 290, 30, 120),
    ("menu, right", "menu-item-2", 736, 290, 30, 120),
    ("menu, submenu", "menu-item-0", 736, 308, 30, 40),
    ("menu, marks", "menu-marked", 612, 438, 34, 64),
    ("window menu, left", "window-menu", 556, 56, 40, 72),
    ("window being moved", "moving", 418, 38, 40, 24),
    ("command window", "run", 0, 0, 40, 30),
]


def report(directory):
    for name, source, left, top, width, height in PARTS:
        with Image.open(directory / f"{source}.png") as picture:
            image = picture.convert("RGB")
        print(f"{directory.name}: {name} ({source}, from {left}, {top})")
        colors = {}

        def sign_of(color, colors=colors):
            if color not in colors:
                place = len(colors)
                colors[color] = SIGNS[place] if place < len(SIGNS) else "?"
            return colors[color]

        rows = ["".join(sign_of(image.getpixel((x, y)))
                        for x in range(left, left + width))
                for y in range(top, top + height)]
        for row, same in itertools.groupby(rows):
            count = len(list(same))
            print(f"  {row}" + (f" x{count}" if count > 1 else ""))
        print("  " + " ".join(f"{sign}={red:02X}{green:02X}{blue:02X}"
                              for (red, green, blue), sign in colors.items()
                              if sign != "?"))


def main():
    for scheme in ("default", "green", "glisp"):
        report(pathlib.Path(sys.argv[1]) / scheme)


if __name__ == "__main__":
    main()
