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

# name, picture, left, top, width, height. What differs between the black
# background, 000000, and the white one, ffffff, is translucent
PARTS = [
    ("window, right", "picture/frames", 308, 340, 34, 21),
    ("window, left", "picture/frames", 40, 340, 24, 21),
    ("window, below left", "picture/frames", 40, 507, 34, 8),
    ("window, below right", "picture/frames", 308, 507, 34, 8),
    *((f"window without the focus, {side}", f"{background}/frames", left, top,
       width, height)
      for background in ("000000", "ffffff")
      for side, left, top, width, height in (("right", 308, 40, 34, 21),
                                             ("below left", 40, 207, 34, 8))),
    ("button at the left, pressed", "picture/press-window-shade", 42, 342, 15,
     15),
    ("button maximize, pressed", "picture/press-window-maximize", 310, 342, 15,
     15),
    ("button close, pressed", "picture/press-window-close", 325, 342, 15, 15),
    ("window that cannot be resized, right", "picture/fixed", 308, 40, 34, 21),
    *((f"menu, {side}", f"{background}/{name}", left, 98, 14, 50)
      for background in ("000000", "ffffff")
      for side, name, left in (("left", "menu-first", 598),
                               ("right", "menu-sub", 676))),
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
