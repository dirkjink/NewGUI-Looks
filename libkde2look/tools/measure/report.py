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
    ("window, upper left", "plain", 44, 64, 40, 46),
    ("window, buttons", "plain", 846, 64, 66, 24),
    ("window, lower left", "plain", 44, 640, 26, 12),
    ("window, lower right", "plain", 886, 640, 26, 12),
    ("window behind, left", "plain", 945, 60, 20, 48),
    ("window behind, buttons", "plain", 1115, 60, 68, 24),
    ("window button hover", "hover-window-0", 890, 64, 22, 22),
    ("window button pressed", "press-window-0", 890, 64, 22, 22),
    ("button, rest", "plain", 58, 145, 8, 26),
    ("button, rest, right", "plain", 130, 145, 8, 26),
    ("button, hover", "hover-button", 158, 145, 8, 26),
    ("button, pressed", "plain", 258, 145, 8, 26),
    ("button, pressed, right", "plain", 330, 145, 8, 26),
    ("button, on", "plain", 358, 145, 8, 26),
    ("button, disabled", "plain", 458, 145, 8, 26),
    ("button, default", "plain", 658, 145, 8, 26),
    ("button, focus", "focus-button", 58, 145, 14, 26),
    ("button, 40 high", "plain", 718, 380, 8, 40),
    ("button, 80 high", "plain", 738, 520, 8, 80),
    ("check, rest", "plain", 58, 182, 15, 15),
    ("check, pressed", "plain", 258, 182, 15, 15),
    ("check, on", "plain", 358, 182, 15, 15),
    ("check, disabled on", "plain", 558, 182, 15, 15),
    ("check, mixed", "plain", 658, 182, 15, 15),
    ("check, focus", "focus-check", 58, 180, 60, 19),
    ("radio, rest", "plain", 58, 207, 15, 15),
    ("radio, pressed", "plain", 258, 207, 15, 15),
    ("radio, on", "plain", 358, 207, 15, 15),
    ("entry, rest", "plain", 58, 235, 8, 22),
    ("entry, focus", "focus-edit", 158, 235, 8, 22),
    ("entry, disabled", "plain", 258, 235, 8, 22),
    ("drop-down, left", "plain", 358, 235, 8, 22),
    ("drop-down, right", "plain", 414, 235, 24, 22),
    ("drop-down, focus", "focus-combo", 458, 235, 80, 22),
    ("spinner, rest", "plain", 680, 235, 18, 23),
    ("spinner, hover", "hover-spin", 680, 235, 18, 23),
    ("spinner, pressed", "press-spin", 680, 235, 18, 23),
    ("progress", "plain", 58, 270, 40, 23),
    ("slider, left end", "plain", 58, 305, 8, 16),
    ("slider, thumb", "plain", 95, 305, 26, 16),
    ("slider, right end", "plain", 170, 305, 8, 16),
    ("slider, upright", "plain", 668, 300, 16, 40),
    ("bar, above", "plain", 798, 275, 16, 20),
    ("bar, thumb", "plain", 798, 320, 16, 34),
    ("bar, thumb pressed", "press-bar", 798, 320, 16, 34),
    ("bar, button pressed", "press-bar-button", 798, 275, 16, 20),
    ("bar, below", "plain", 798, 390, 16, 35),
    ("bar, disabled", "plain", 848, 275, 16, 20),
    ("bar, level", "plain", 58, 340, 60, 16),
    ("tabs", "plain", 58, 375, 60, 28),
    ("tabs, below", "plain", 278, 432, 60, 32),
    ("tabs, page corner", "plain", 250, 455, 10, 12),
    ("list, titles", "plain", 58, 475, 40, 26),
    ("list, title, right", "plain", 190, 475, 16, 26),
    ("list, title pressed", "press-title", 58, 475, 40, 26),
    ("list, rows", "plain", 58, 498, 40, 60),
    ("group", "plain", 278, 475, 50, 14),
    ("split, above", "plain", 473, 475, 10, 8),
    ("split, below", "plain", 473, 548, 10, 8),
    ("menu bar, right", "plain", 890, 84, 18, 27),
    ("menu bar, open", "press-menubar", 46, 84, 40, 27),
    ("tool, hover", "hover-tool", 57, 110, 20, 26),
    ("tool, pressed", "press-tool", 57, 110, 20, 26),
    ("menu, left", "menu", 300, 680, 34, 46),
    ("menu, right", "menu", 385, 680, 26, 84),
    ("menu, chosen", "menu-more", 300, 740, 34, 24),
]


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
