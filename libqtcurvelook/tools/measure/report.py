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
    ("button, rest", "plain", 54, 134, 10, 23),
    ("button, rest, at the right", "plain", 126, 134, 8, 23),
    ("button, hover", "hover-button", 154, 134, 10, 23),
    ("button, pressed", "plain", 254, 134, 10, 23),
    ("button, on", "plain", 354, 134, 10, 23),
    ("button, focus", "focus-button", 54, 134, 10, 23),
    ("button, default", "plain", 654, 134, 10, 23),
    ("button, disabled", "plain", 454, 134, 10, 23),
    ("button of the tool bar, hover", "hover-tool", 52, 101, 24, 22),
    ("check box, rest", "plain", 54, 169, 17, 17),
    ("check box, hover", "hover-check", 154, 169, 17, 17),
    ("check box, pressed", "plain", 254, 169, 17, 17),
    ("check box, on", "plain", 354, 169, 17, 17),
    ("check box, disabled and on", "plain", 554, 169, 17, 17),
    ("check box, mixed", "plain", 654, 169, 17, 17),
    ("radio button, rest", "plain", 54, 194, 17, 17),
    ("radio button, on", "plain", 354, 194, 17, 17),
    ("radio button, disabled and on", "plain", 554, 194, 17, 17),
    ("text field, rest", "plain", 54, 224, 8, 20),
    ("text field, rest, at the right", "plain", 126, 224, 8, 20),
    ("text field, hover", "hover-edit", 54, 224, 8, 20),
    ("text field, focus", "focus-edit", 154, 224, 8, 20),
    ("text field, disabled", "plain", 254, 224, 8, 20),
    ("drop-down, rest", "plain", 410, 224, 24, 23),
    ("drop-down, hover", "hover-combo", 410, 224, 24, 23),
    ("drop-down, focus", "focus-combo", 510, 224, 24, 23),
    ("drop-down, disabled", "plain", 610, 224, 24, 23),
    ("spinner, rest", "plain", 694, 224, 20, 20),
    ("spinner, hover", "hover-spin", 694, 224, 20, 20),
    ("spinner, pressed", "press-spin", 694, 224, 20, 20),
    ("progress bar", "plain", 78, 259, 20, 22),
    ("slider, rest", "plain", 88, 294, 32, 23),
    ("slider, hover", "hover-slider", 88, 294, 32, 23),
    ("slider with marks", "plain", 184, 294, 30, 28),
    ("slider, disabled", "plain", 348, 294, 32, 23),
    ("slider, upright", "plain", 664, 300, 23, 34),
    ("scroll bar, above", "plain", 794, 264, 15, 24),
    ("scroll bar, the arrow, hover", "hover-bar-button", 794, 264, 15, 15),
    ("scroll bar, the thumb", "plain", 794, 304, 15, 42),
    ("scroll bar, the thumb, hover", "hover-bar", 794, 304, 15, 42),
    ("scroll bar, the thumb, pressed", "press-bar", 794, 304, 15, 42),
    ("scroll bar, nothing to scroll", "plain", 844, 264, 15, 40),
    ("tabs, above", "plain", 80, 362, 62, 28),
    ("tabs, hover", "hover-tab", 52, 362, 62, 28),
    ("tabs, focus", "focus-tab", 96, 362, 46, 28),
    ("tabs, below", "plain", 280, 426, 62, 30),
    ("tabs, at the left", "plain", 452, 364, 30, 60),
    ("group", "plain", 274, 464, 16, 30),
    ("title of a column", "plain", 150, 464, 24, 24),
    ("title of a column, hover", "hover-title", 120, 464, 24, 24),
    ("title of a column, pressed", "press-title", 120, 464, 24, 24),
    ("rows of a tree", "plain", 54, 484, 30, 50),
    ("chosen row, list with the focus", "focus-list", 54, 484, 30, 18),
    ("split view", "plain", 471, 496, 7, 14),
    ("menu, check box and chosen item", "menu", 298, 658, 34, 56),
    ("menu bar, open title", "hover-menubar", 44, 78, 36, 24),
    ("window, at the left", "plain", 40, 60, 56, 20),
    ("window, at the right", "plain", 838, 60, 72, 20),
    ("window, below", "plain", 890, 632, 20, 12),
    ("window without the focus, at the right", "plain", 1113, 60, 72, 20),
    ("window, close, hover", "hover-window-0", 890, 60, 20, 18),
    ("window, close, pressed", "press-window-0", 890, 60, 20, 18),
    ("window, maximize, hover", "hover-window-1", 857, 60, 18, 18),
    ("window, minimize, hover", "hover-window-2", 840, 60, 18, 18),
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
    for scheme in ("default", "green", "dark"):
        report(pathlib.Path(sys.argv[1]) / scheme)


if __name__ == "__main__":
    main()
