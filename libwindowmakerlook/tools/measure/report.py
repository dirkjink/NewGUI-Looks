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
    ("window, left", "plain", 60, 40, 30, 26),
    ("window, right", "plain", 674, 40, 28, 26),
    ("window, below left", "plain", 60, 370, 32, 14),
    ("window, below right", "plain", 668, 370, 34, 14),
    ("window without the focus, left", "other-window", 60, 40, 30, 26),
    ("window without the focus, right", "other-window", 674, 40, 28, 26),
    ("minimize, pressed", "press-minimize", 60, 40, 26, 24),
    ("close, pressed", "press-close", 676, 40, 26, 24),
    ("minimize, under the mouse", "hover-minimize", 60, 40, 26, 24),
    ("button", "plain", 71, 74, 80, 24),
    ("button, on", "plain", 161, 74, 80, 24),
    ("button, disabled", "plain", 251, 74, 80, 24),
    ("button, under the mouse", "hover-button", 71, 74, 80, 24),
    ("button, pressed", "press-button", 71, 74, 80, 24),
    ("button, on and pressed", "press-button-on", 161, 74, 80, 24),
    ("check box", "plain", 71, 108, 20, 20),
    ("check box, on", "plain", 161, 108, 20, 20),
    ("check box, pressed", "press-check", 71, 108, 20, 20),
    ("radio button", "plain", 71, 134, 20, 20),
    ("radio button, on", "plain", 161, 134, 20, 20),
    ("radio button, pressed", "press-radio", 71, 134, 20, 20),
    ("drop-down", "plain", 71, 164, 110, 20),
    ("drop-down, pressed", "press-choice", 71, 164, 110, 20),
    ("button with a menu", "plain", 191, 164, 110, 20),
    ("text field", "plain", 71, 194, 110, 20),
    ("text field, disabled", "plain", 311, 194, 110, 20),
    ("text field, chosen text", "field-chosen", 71, 194, 110, 20),
    ("slider", "plain", 124, 224, 40, 20),
    ("slider, pressed", "press-slider", 124, 224, 40, 20),
    ("slider, upright", "plain", 404, 258, 20, 28),
    ("progress bar", "plain", 251, 226, 140, 16),
    ("group", "plain", 69, 250, 30, 20),
    ("group, below", "plain", 210, 296, 18, 10),
    ("bar across, left", "plain", 71, 316, 50, 20),
    ("bar across, right", "plain", 180, 316, 46, 20),
    ("bar across, button pressed", "press-bar-right", 180, 316, 46, 20),
    ("bar with nothing to scroll", "plain", 236, 316, 40, 20),
    ("bar upright, above", "plain", 441, 74, 30, 40),
    ("bar upright, below", "plain", 441, 140, 30, 44),
    ("list, chosen row", "plain", 460, 86, 40, 20),
    ("tabs", "plain", 441, 192, 160, 24),
    ("tabs, another chosen", "tab", 441, 192, 160, 24),
    ("page of tabs, below", "plain", 676, 280, 18, 16),
    ("handle between views", "plain", 556, 324, 20, 20),
    ("titles of columns", "other-window", 69, 432, 150, 26),
    ("menu, left", "menu-submenu", 146, 422, 30, 46),
    ("menu, right", "menu-submenu", 230, 422, 28, 46),
    ("menu, submenu", "menu-submenu", 230, 550, 28, 66),
]


def report(directory):
    for name, source, left, top, width, height in PARTS:
        with Image.open(directory / f"{source}.ppm") as picture:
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
    for scheme in ("default", "green", "pale"):
        report(pathlib.Path(sys.argv[1]) / scheme)


if __name__ == "__main__":
    main()
