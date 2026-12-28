#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints parts of the pictures run.sh has taken, a character for each pixel.

Usage: report.py <directory of the pictures>

A "#" is a black pixel and a "." a white one; the screen has no other. "x4"
after a row stands for four rows like it. Needs Pillow.
"""

import itertools
import pathlib
import sys

from PIL import Image

# name, picture, left, top, right, bottom
PARTS = (
    ("button", "controls", 24, 212, 60, 236),
    ("button, selected", "controls", 120, 212, 150, 236),
    ("button that ends the dialog", "controls", 215, 211, 240, 237),
    ("default button", "controls", 310, 210, 335, 238),
    ("button, disabled", "controls", 505, 212, 545, 236),
    ("radio buttons", "controls", 24, 244, 90, 270),
    ("field with the text cursor", "controls", 200, 244, 290, 270),
    ("field in a box", "controls", 472, 244, 500, 270),
    ("patterns, from light to dark", "controls", 26, 276, 345, 308),
    ("shadow and outline", "controls", 350, 274, 460, 310),
    ("crossed, checked, selected", "controls", 464, 276, 576, 308),
    ("signs", "controls", 48, 316, 268, 342),
    ("frame of a dialog", "controls", 8, 194, 30, 210),
    ("title bar, at the left", "controls", 286, 27, 320, 60),
    ("title bar, around the title", "controls", 420, 28, 496, 52),
    ("title bar, at the right", "controls", 590, 28, 634, 60),
    ("scroll bar, above", "controls", 608, 64, 634, 104),
    ("scroll bars, where they meet", "controls", 590, 144, 634, 184),
    ("scroll bar, at the left", "controls", 286, 158, 370, 184),
    ("title bar without the focus", "controls", 5, 28, 30, 50),
    ("frame without the focus", "controls", 240, 140, 272, 184),
    ("button that closes, pressed", "close", 286, 27, 320, 52),
    ("button that maximizes, pressed", "full", 608, 27, 634, 52),
    ("open title of a menu", "title", 60, 0, 110, 24),
    ("menu with an item under the mouse", "item", 60, 16, 130, 86),
    ("menu, at the right", "item", 215, 60, 230, 86),
)


def main():
    directory = pathlib.Path(sys.argv[1])
    pictures = {}
    for name, source, left, top, right, bottom in PARTS:
        if source not in pictures:
            with Image.open(directory / f"{source}.png") as image:
                pictures[source] = image.convert("L")
        image = pictures[source]
        print(f"{name} ({source}, from {left}, {top})")
        rows = ["".join("#" if image.getpixel((x, y)) < 128 else "."
                        for x in range(left, right))
                for y in range(top, bottom)]
        for row, same in itertools.groupby(rows):
            count = len(list(same))
            print(f"  {row}" + (f" x{count}" if count > 1 else ""))


if __name__ == "__main__":
    main()
