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
    ("button", "controls", 32, 75, 22, 30),
    ("button under the mouse", "controls", 132, 75, 22, 30),
    ("button, pressed", "controls", 232, 75, 22, 30),
    ("button with the focus", "controls", 332, 75, 30, 30),
    ("button, disabled", "controls", 432, 75, 22, 30),
    ("default button", "controls", 532, 75, 22, 30),
    ("toggle button, on", "controls", 332, 107, 22, 30),
    ("check box", "controls", 36, 145, 18, 16),
    ("check box under the mouse", "controls", 136, 145, 18, 16),
    ("check box, pressed", "controls", 236, 145, 18, 16),
    ("check box, on", "controls", 336, 145, 18, 16),
    ("check box, disabled", "controls", 436, 145, 18, 16),
    ("check box with the focus", "check", 36, 142, 82, 22),
    ("radio button", "controls", 36, 177, 16, 16),
    ("radio button under the mouse", "controls", 136, 177, 16, 16),
    ("radio button, on", "controls", 336, 177, 16, 16),
    ("radio button, disabled", "controls", 436, 177, 16, 16),
    ("text field", "controls", 32, 205, 10, 24),
    ("text field, at the right", "controls", 114, 205, 14, 24),
    ("text field, disabled", "controls", 142, 205, 10, 24),
    ("drop-down, at the left", "controls", 32, 235, 10, 28),
    ("drop-down, at the right", "controls", 110, 235, 26, 28),
    ("drop-down, disabled", "controls", 220, 235, 26, 28),
    ("drop-down with the focus", "drop-down", 32, 235, 24, 28),
    ("spinner", "controls", 405, 235, 22, 24),
    ("spinner, pressed", "spinner", 405, 235, 22, 24),
    ("slider", "controls", 38, 274, 70, 22),
    ("slider, disabled", "controls", 246, 274, 20, 22),
    ("marks of a slider", "controls", 356, 278, 40, 26),
    ("slider, vertical", "controls", 520, 258, 24, 24),
    ("progress bar", "controls", 32, 325, 66, 20),
    ("scroll bar, above", "controls", 582, 205, 21, 22),
    ("scroll bar, the thumb", "controls", 582, 236, 21, 44),
    ("scroll bar, at the left", "controls", 612, 205, 40, 20),
    ("scroll bar, disabled", "controls", 640, 230, 23, 22),
    ("scroll bar, arrow pressed", "arrow", 582, 205, 21, 22),
    ("tabs above", "controls", 32, 356, 110, 32),
    ("page of the tabs, at the right", "controls", 182, 440, 16, 18),
    ("tabs below", "controls", 202, 410, 110, 48),
    ("tabs at the left", "controls", 372, 356, 80, 48),
    ("tabs at the right", "tab", 630, 356, 80, 48),
    ("table", "controls", 32, 466, 90, 56),
    ("tree", "controls", 212, 466, 60, 48),
    ("list", "controls", 380, 480, 30, 24),
    ("split view", "controls", 520, 465, 20, 24),
    ("group", "controls", 604, 466, 60, 16),
    ("tool bar", "controls", 32, 564, 46, 36),
    ("tool tip", "controls", 370, 564, 32, 22),
    ("signs of windows", "controls", 424, 572, 110, 16),
    ("signs of windows, pressed", "controls", 424, 602, 110, 16),
    ("frame, at the left", "controls", 18, 18, 36, 32),
    ("title bar, beside the title", "controls", 100, 22, 40, 26),
    ("frame, at the right", "controls", 735, 18, 56, 32),
    ("frame, below at the left", "controls", 16, 676, 36, 18),
    ("frame without the focus, at the left", "controls", 828, 18, 30, 32),
    ("frame without the focus, at the right", "controls", 1000, 18, 52, 32),
    ("frame of a dialog", "controls", 828, 158, 30, 32),
    ("button that closes, pressed", "window", 735, 18, 56, 30),
    ("menu bar", "controls", 100, 43, 4, 26),
    ("open menu", "menu", 20, 44, 90, 130),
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
