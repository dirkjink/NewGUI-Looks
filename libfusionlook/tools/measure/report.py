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
PARTS = (
    ("button, rest", "button-rest", 3, 3, 10, 26),
    ("button, hover", "button-hover", 3, 3, 10, 26),
    ("button, pressed", "button-pressed", 3, 3, 10, 26),
    ("button, on", "button-on", 3, 3, 10, 26),
    ("button, focus", "button-focus", 3, 3, 10, 26),
    ("button, default", "button-default", 3, 3, 10, 26),
    ("button, disabled", "button-disabled", 3, 3, 10, 26),
    ("button, menu", "button-menu", 44, 3, 20, 26),
    ("check box, rest", "check-rest", 3, 4, 18, 18),
    ("check box, pressed", "check-pressed", 3, 4, 18, 18),
    ("check box, on", "check-on", 3, 4, 18, 18),
    ("check box, focus", "check-focus", 3, 4, 18, 18),
    ("check box, disabled", "check-disabled", 3, 4, 18, 18),
    ("check box, disabled-on", "check-disabled-on", 3, 4, 18, 18),
    ("check box, mixed", "check-mixed", 3, 4, 18, 18),
    ("radio button, rest", "radio-rest", 3, 4, 18, 18),
    ("radio button, pressed", "radio-pressed", 3, 4, 18, 18),
    ("radio button, on", "radio-on", 3, 4, 18, 18),
    ("radio button, focus", "radio-focus", 3, 4, 18, 18),
    ("radio button, disabled", "radio-disabled", 3, 4, 18, 18),
    ("radio button, disabled-on", "radio-disabled-on", 3, 4, 18, 18),
    ("text field, rest", "field-rest", 3, 3, 10, 26),
    ("text field, focus", "field-focus", 3, 3, 10, 26),
    ("text field, disabled", "field-disabled", 3, 3, 10, 26),
    ("drop-down, rest", "drop-down-rest", 60, 3, 26, 26),
    ("drop-down, focus", "drop-down-focus", 60, 3, 26, 26),
    ("drop-down, disabled", "drop-down-disabled", 60, 3, 26, 26),
    ("spinner, rest", "spinner-rest", 44, 3, 22, 26),
    ("spinner, pressed", "spinner-pressed", 44, 3, 22, 26),
    ("slider, rest", "slider-level-rest", 36, 3, 34, 28),
    ("slider, focus", "slider-level-focus", 36, 3, 34, 28),
    ("slider, disabled", "slider-level-disabled", 36, 3, 34, 28),
    ("slider, upright", "slider-upright-rest", 3, 56, 30, 30),
    ("scroll bar, above", "scroll-bar-thumb-upright-rest", 3, 3, 16, 20),
    ("scroll bar, the thumb", "scroll-bar-thumb-upright-rest", 3, 40, 16, 16),
    ("scroll bar, thumb pressed", "scroll-bar-thumb-upright-pressed", 3, 40, 16, 16),
    ("scroll bar, arrow pressed", "scroll-bar-arrow-upright-pressed", 3, 3, 16, 20),
    ("scroll bar, nothing to scroll", "scroll-bar-thumb-upright-disabled", 3, 3, 16, 24),
    ("progress bar", "progress", 34, 3, 20, 22),
    ("tabs, north", "tabs-north", 40, 0, 24, 30),
    ("tabs, south", "tabs-south", 40, 90, 24, 30),
    ("tabs, west", "tabs-west", 0, 34, 30, 24),
    ("tabs, east", "tabs-east", 150, 34, 30, 24),
    ("group", "group", 0, 10, 16, 16),
    ("list and tree", "tree", 0, 16, 36, 40),
    ("title of a column", "title-rest", 3, 3, 62, 24),
    ("menu", "menu", 3, 3, 8, 8),
    ("menu, chosen item", "menu-item-hover", 3, 3, 10, 24),
    ("menu, check box", "menu-check-rest", 3, 3, 40, 24),
    ("menu, radio item", "menu-radio-rest", 3, 3, 40, 24),
    ("menu, submenu", "menu-submenu-rest", 84, 3, 20, 24),
    ("menu, line", "menu-line-rest", 3, 3, 10, 11),
    ("menu bar", "menu-bar", 3, 3, 8, 24),
    ("menu bar, open title", "menu-bar-pressed", 3, 3, 10, 24),
    ("split view", "splitter", 3, 20, 8, 28),
    ("tool bar", "tool-bar", 3, 3, 8, 32),
    ("tool tip", "tool-tip", 3, 3, 8, 22),
    ("window, at the left", "windows", 28, 138, 30, 34),
    ("window, at the right", "windows", 204, 138, 68, 34),
    ("window, below", "windows", 250, 240, 22, 12),
    ("window without the focus, at the left", "windows", 8, 8, 30, 34),
    ("window without the focus, at the right", "windows", 184, 8, 68, 34),
    ("button that closes, pressed", "close-pressed", 218, 3, 26, 26),
)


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
    for scheme in ("light", "dark"):
        report(pathlib.Path(sys.argv[1]) / scheme)


if __name__ == "__main__":
    main()
