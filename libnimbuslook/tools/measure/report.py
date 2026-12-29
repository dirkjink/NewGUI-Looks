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
SIGNS = ".#" + string.ascii_letters + string.digits

# name, picture, left, top, width, height
PARTS = (
    ("button", "default", 10, 10, 10, 27),
    ("button under the mouse", "default", 110, 10, 10, 27),
    ("button, pressed", "default", 210, 10, 10, 27),
    ("button, disabled", "default", 410, 10, 10, 27),
    ("default button", "default", 610, 10, 10, 27),
    ("toggle button, on", "default", 310, 46, 10, 27),
    ("toggle button, disabled and on", "default", 510, 46, 10, 27),
    ("check box", "default", 10, 82, 18, 18),
    ("check box under the mouse", "default", 110, 82, 18, 18),
    ("check box, pressed", "default", 210, 82, 18, 18),
    ("check box, on", "default", 310, 82, 18, 18),
    ("check box, disabled", "default", 410, 82, 18, 18),
    ("check box, disabled and on", "default", 510, 82, 18, 18),
    ("radio button", "default", 10, 118, 18, 18),
    ("radio button under the mouse", "default", 110, 118, 18, 18),
    ("radio button, pressed", "default", 210, 118, 18, 18),
    ("radio button, on", "default", 310, 118, 18, 18),
    ("radio button, disabled", "default", 410, 118, 18, 18),
    ("radio button, disabled and on", "default", 510, 118, 18, 18),
    ("text field", "default", 10, 160, 8, 27),
    ("text field, disabled", "default", 120, 160, 8, 27),
    ("drop-down, at the left", "default", 10, 196, 8, 25),
    ("drop-down, at the right", "default", 88, 196, 22, 25),
    ("drop-down, disabled, at the right", "default", 198, 196, 22, 25),
    ("spinner", "default", 374, 196, 26, 28),
    ("spinner, disabled", "default", 444, 196, 26, 28),
    ("slider", "default", 60, 236, 26, 21),
    ("slider, disabled", "default", 220, 236, 26, 21),
    ("marks of a slider", "default", 334, 236, 20, 29),
    ("progress bar, where the filled part ends", "default", 60, 280, 20, 19),
    ("progress bar, disabled", "default", 380, 280, 20, 19),
    ("scroll bar, above", "default", 558, 158, 18, 40),
    ("scroll bar, the thumb", "default", 558, 190, 18, 42),
    ("scroll bar, at the left", "default", 588, 158, 60, 18),
    ("scroll bar, disabled", "default", 618, 184, 18, 24),
    ("tabs above", "default", 18, 310, 24, 32),
    ("chosen tab", "default", 58, 310, 24, 32),
    ("tabs below", "default", 203, 378, 24, 32),
    ("tabs at the left", "default", 380, 340, 60, 30),
    ("tabs at the right", "default", 680, 340, 60, 30),
    ("table, titles", "default", 84, 420, 24, 28),
    ("tree", "default", 192, 422, 24, 20),
    ("list", "default", 360, 440, 12, 24),
    ("split view", "default", 498, 455, 18, 30),
    ("group", "default", 580, 432, 14, 16),
    ("tool bar", "default", 8, 530, 20, 32),
    ("menu bar", "default", 140, 568, 4, 24),
    ("menu, marks", "default", 10, 594, 34, 126),
    ("title bar, at the left", "default", 238, 578, 36, 30),
    ("title bar, at the right", "default", 380, 578, 74, 30),
    ("frame, below at the right", "default", 436, 686, 18, 18),
    ("title bar without the focus, at the right", "default", 600, 578, 74, 30),
    ("default button, green", "green", 610, 10, 10, 27),
    ("button, green", "green", 10, 10, 10, 27),
    ("button, dark", "dark", 10, 10, 10, 27),
)


def main():
    directory = pathlib.Path(sys.argv[1])
    pictures = {}
    for name, source, left, top, width, height in PARTS:
        if source not in pictures:
            with Image.open(directory / f"{source}.png") as image:
                pictures[source] = image.convert("RGB")
        image = pictures[source]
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


if __name__ == "__main__":
    main()
