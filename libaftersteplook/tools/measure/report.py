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
SIGNS = (".#" + string.ascii_letters + string.digits + "+*-=/%&@$!"
         + "".join(map(chr, itertools.chain(range(0x3B1, 0x3CA),
                                            range(0x430, 0x460)))))

# name, picture, left, top, width, height
PARTS = [
    ("window, left", "frames", 0, 30, 40, 29),
    ("window, right", "frames", 236, 30, 66, 29),
    ("window, below left", "frames", 0, 206, 40, 10),
    ("window, below right", "frames", 264, 206, 38, 10),
    ("window behind, left", "frames-below", 0, 30, 40, 29),
    ("window behind, right", "frames-below", 236, 30, 66, 29),
    ("window behind, below left", "frames-below", 0, 206, 40, 10),
    ("button windows, pressed", "press-window-windows", 4, 34, 20, 22),
    ("button zoom, under the mouse", "hover-window-zoom", 240, 34, 20, 20),
    ("button zoom, pressed", "press-window-zoom", 240, 34, 20, 20),
    ("button minimize, pressed", "press-window-minimize", 258, 34, 20, 20),
    ("button close, pressed", "press-window-close", 276, 34, 20, 20),
    ("menu, title at the left", "menu-3", 299, 75, 40, 26),
    ("menu, title at the right", "menu-3", 480, 75, 48, 26),
    ("menu, item at the left", "menu-3", 299, 124, 12, 24),
    ("menu, item at the right", "menu-3", 504, 124, 24, 24),
    ("menu, chosen item at the left", "menu-3", 299, 172, 12, 24),
    ("menu, chosen item at the right", "menu-3", 504, 172, 24, 24),
    ("menu, below", "menu-3", 299, 288, 40, 11),
    ("name of a button", "hover-window-close", 295, 54, 40, 26),
]


def report(directory):
    for name, source, left, top, width, height in PARTS:
        with Image.open(directory / f"{source}.png") as picture:
            image = picture.convert("RGB")
        print(f"{name} ({source}, from {left}, {top})")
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
    report(pathlib.Path(sys.argv[1]))


if __name__ == "__main__":
    main()
