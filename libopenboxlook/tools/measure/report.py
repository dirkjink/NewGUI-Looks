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
    ("window, left", "frames", 0, 172, 30, 20),
    ("window, right", "frames", 256, 172, 46, 20),
    ("window, title", "frames", 110, 172, 60, 18),
    ("window, below left", "frames", 0, 334, 28, 12),
    ("window, below right", "frames", 274, 334, 30, 12),
    ("window without the focus, left", "frames", 0, 0, 30, 20),
    ("window without the focus, right", "frames", 256, 0, 46, 20),
    ("window without the focus, below left", "frames", 0, 164, 28, 9),
    ("button minimize, pressed", "press-window-minimize", 260, 173, 15, 15),
    ("button maximize, pressed", "press-window-maximize", 273, 173, 15, 15),
    ("button close, pressed", "press-window-close", 286, 173, 15, 15),
    ("window that cannot be resized, below right", "fixed", 274, 164, 30, 9),
    ("menu, left", "menu-item", 498, 314, 14, 60),
    ("menu, right", "menu-item", 578, 314, 20, 60),
    ("menu, below left", "menu-item", 498, 450, 14, 8),
    ("menu, below right", "menu-item", 578, 450, 20, 8),
    ("menu of a window, signs", "menu-window", 149, 24, 24, 188),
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
