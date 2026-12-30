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
    *((f"window, {side} ({variant})", f"{variant}/frames", left, top, width,
       height)
      for variant in ("default", "green", "dark")
      for side, left, top, width, height in (
          ("left", 40, 340, 24, 24),
          ("title", 170, 340, 34, 21),
          ("right", 286, 340, 64, 24),
          ("below left", 40, 507, 12, 9),
          ("below right", 338, 507, 12, 9))),
    *((f"window without the focus, {side} ({variant})", f"{variant}/frames",
       left, top, width, height)
      for variant in ("default", "dark")
      for side, left, top, width, height in (("right", 286, 40, 64, 24),
                                             ("below left", 40, 207, 12, 9))),
    *((f"button {name}, {state} ({variant})", f"{variant}/{picture}-{name}",
       left, 343, 16, 16)
      for variant in ("default", "dark")
      for name, left in (("minimize", 297), ("maximize", 313), ("close", 329))
      for state, picture in (("under the mouse", "hover"),
                             ("pressed", "press"))),
    ("button of the menu, under the mouse", "default/hover-menu", 45, 343, 16,
     16),
    ("long title, left", "default/frames-long", 40, 340, 44, 21),
    ("window that cannot be resized, right", "default/fixed", 286, 340, 64, 21),
    ("maximized window, left", "default/maximized", 0, 0, 20, 18),
    ("maximized window, right", "default/maximized", 1140, 0, 60, 18),
    ("dialog, left", "default/dialog", 400, 40, 30, 17),
    ("dialog, right", "default/dialog", 540, 40, 63, 17),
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
