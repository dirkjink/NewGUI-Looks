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
    ("button, rest", "plain", 52, 126, 10, 28),
    ("button, rest, at the right", "plain", 126, 126, 10, 28),
    ("button, hover", "hover-button", 152, 126, 10, 28),
    ("button, pressed", "plain", 252, 126, 10, 28),
    ("button, on", "plain", 352, 126, 10, 28),
    ("button, focus", "focus-button", 52, 126, 10, 28),
    ("button, disabled", "plain", 452, 126, 10, 28),
    ("button, default", "plain", 652, 126, 10, 32),
    ("button of the tool bar, hover", "hover-tool", 54, 94, 18, 24),
    ("check box, rest", "plain", 52, 164, 17, 17),
    ("check box, hover", "hover-check", 152, 164, 17, 17),
    ("check box, pressed", "plain", 252, 164, 17, 17),
    ("check box, on", "plain", 352, 164, 17, 17),
    ("check box, disabled", "plain", 452, 164, 17, 17),
    ("check box, disabled and on", "plain", 552, 164, 17, 17),
    ("check box, mixed", "plain", 652, 164, 17, 17),
    ("check box, focus, with its label", "focus-check", 52, 162, 62, 22),
    ("radio button, rest", "plain", 52, 189, 17, 17),
    ("radio button, hover", "hover-radio", 152, 189, 17, 17),
    ("radio button, pressed", "plain", 252, 189, 17, 17),
    ("radio button, on", "plain", 352, 189, 17, 17),
    ("radio button, disabled and on", "plain", 552, 189, 17, 17),
    ("text field, rest", "plain", 52, 216, 8, 26),
    ("text field, rest, at the right", "plain", 128, 216, 8, 26),
    ("text field, focus", "focus-edit", 152, 216, 8, 26),
    ("text field, focus, at the right", "focus-edit", 228, 216, 8, 26),
    ("text field, disabled", "plain", 252, 216, 8, 26),
    ("drop-down, rest", "plain", 398, 216, 38, 28),
    ("drop-down, hover", "hover-combo", 408, 216, 28, 26),
    ("drop-down, focus", "focus-combo", 508, 216, 28, 26),
    ("drop-down, disabled", "plain", 608, 216, 28, 26),
    ("spinner, rest", "plain", 714, 216, 22, 26),
    ("spinner, pressed", "press-spin", 714, 216, 22, 26),
    ("progress bar", "plain", 52, 251, 44, 27),
    ("slider, rest", "plain", 88, 286, 30, 28),
    ("slider, hover", "hover-slider", 88, 286, 30, 28),
    ("slider, focus, with marks", "focus-slider", 216, 286, 40, 34),
    ("slider, disabled", "plain", 348, 286, 30, 28),
    ("slider, upright", "plain", 662, 286, 28, 28),
    ("scroll bar, above", "plain", 792, 256, 20, 24),
    ("scroll bar, the thumb", "plain", 792, 326, 20, 34),
    ("scroll bar, the thumb, hover", "hover-bar", 792, 326, 20, 34),
    ("scroll bar, thumb pressed", "press-bar", 792, 326, 20, 34),
    ("scroll bar, button pressed", "press-bar-button", 792, 256, 20, 24),
    ("scroll bar, nothing to scroll", "plain", 842, 256, 20, 74),
    ("tabs, above", "plain", 52, 356, 62, 32),
    ("tabs, hover", "hover-tab", 52, 356, 62, 32),
    ("tabs, focus", "focus-tab", 100, 356, 52, 32),
    ("tabs, below", "plain", 272, 416, 62, 32),
    ("group", "plain", 272, 462, 16, 16),
    ("title of a column", "plain", 196, 456, 20, 28),
    ("title of a column, hover", "hover-title", 52, 456, 20, 28),
    ("title of a column, pressed", "press-title", 52, 456, 20, 28),
    ("rows of a tree", "plain", 52, 482, 42, 54),
    ("split view", "plain", 468, 470, 10, 56),
    ("menu, its line", "menu", 298, 638, 8, 8),
    ("menu, check box and chosen item", "menu", 298, 658, 30, 24),
    ("menu, line between items", "menu", 298, 678, 8, 8),
    ("menu, disabled item", "menu", 324, 700, 30, 16),
    ("menu bar, open title", "menu-open", 44, 66, 36, 26),
    ("window, at the left", "plain", 38, 38, 60, 34),
    ("window, at the right", "plain", 832, 38, 78, 34),
    ("window, below", "plain", 890, 612, 20, 20),
    ("window without the focus, at the left", "plain", 928, 38, 60, 34),
    ("window without the focus, at the right", "plain", 1092, 38, 78, 34),
    ("window without the focus, below", "plain", 1150, 158, 20, 14),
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
