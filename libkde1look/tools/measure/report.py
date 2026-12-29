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
    ("window, upper left", "plain", 44, 64, 40, 28),
    ("window, buttons", "plain", 846, 64, 66, 28),
    ("window, lower right", "plain", 884, 688, 28, 24),
    ("window behind, left", "plain", 945, 60, 40, 28),
    ("window of fixed size, lower right", "plain", 1155, 484, 28, 24),
    ("window button hover", "hover-window-0", 888, 67, 20, 20),
    ("window button pressed", "press-window-1", 866, 67, 20, 20),
    ("button, rest", "plain", 58, 149, 8, 26),
    ("button, rest, right", "plain", 130, 149, 8, 26),
    ("button, hover", "hover-button", 158, 149, 8, 26),
    ("button, pressed", "press-button", 58, 149, 8, 26),
    ("button, on", "plain", 358, 149, 8, 26),
    ("button, on, right", "plain", 430, 149, 8, 26),
    ("button, disabled", "plain", 458, 149, 60, 26),
    ("button, focus", "focus-button", 58, 149, 14, 26),
    ("check, rest", "plain", 58, 187, 13, 13),
    ("check, pressed", "press-check", 58, 187, 13, 13),
    ("check, on", "plain", 358, 187, 13, 13),
    ("check, disabled on", "plain", 558, 187, 13, 13),
    ("check, focus", "focus-check", 58, 184, 60, 19),
    ("radio, rest", "plain", 58, 212, 13, 13),
    ("radio, pressed", "press-radio", 58, 212, 13, 13),
    ("radio, on", "plain", 358, 212, 13, 13),
    ("entry, rest", "plain", 58, 239, 8, 24),
    ("entry, focus", "focus-edit", 158, 239, 8, 24),
    ("entry, disabled", "plain", 258, 239, 60, 24),
    ("drop-down, right", "plain", 414, 239, 24, 26),
    ("drop-down, focus", "focus-combo", 458, 239, 80, 26),
    ("drop-down, disabled", "plain", 614, 239, 24, 26),
    ("spinner", "plain", 678, 239, 20, 24),
    ("spinner, pressed", "press-spin", 678, 239, 20, 24),
    ("number", "plain", 690, 579, 18, 24),
    ("number, pressed", "press-number", 690, 579, 18, 24),
    ("progress", "plain", 58, 274, 60, 20),
    ("progress, blocks", "plain", 738, 579, 60, 20),
    ("slider", "plain", 58, 309, 60, 16),
    ("slider, marks", "plain", 188, 309, 60, 23),
    ("slider, focus", "focus-slider", 58, 309, 60, 16),
    ("slider, upright", "plain", 668, 279, 16, 100),
    ("bar, above", "plain", 798, 279, 16, 20),
    ("bar, thumb", "plain", 798, 300, 16, 40),
    ("bar, below", "plain", 798, 409, 16, 20),
    ("bar, disabled", "plain", 848, 279, 16, 20),
    ("bar, level, left", "plain", 58, 344, 20, 16),
    ("bar, level, right", "plain", 188, 344, 20, 16),
    ("bar, button pressed", "press-bar-button", 798, 279, 16, 20),
    ("bar, thumb held", "press-bar", 798, 300, 16, 40),
    ("tabs", "plain", 56, 378, 154, 30),
    ("tabs, page corner", "plain", 250, 460, 12, 12),
    ("tabs, below", "plain", 276, 436, 154, 30),
    ("list, titles", "plain", 58, 479, 40, 26),
    ("list, title pressed", "press-title", 58, 479, 40, 26),
    ("list, rows", "plain", 58, 500, 60, 60),
    ("list, focus", "focus-list", 58, 500, 60, 60),
    ("group", "plain", 278, 479, 50, 14),
    ("split, above", "plain", 470, 479, 18, 12),
    ("split, below", "plain", 470, 549, 18, 12),
    ("line", "plain", 556, 517, 12, 8),
    ("menu bar, open", "press-menubar", 56, 88, 42, 28),
    ("menu bar, right", "plain", 890, 88, 22, 28),
    ("tool, hover", "hover-tool", 60, 112, 34, 28),
    ("tool, pressed", "press-tool", 60, 112, 34, 28),
    ("menu, left", "menu", 300, 740, 40, 98),
    ("menu, right", "menu", 374, 740, 40, 98),
    ("menu, chosen", "menu-more", 300, 764, 40, 28),
    ("tool tip", "tip", 1085, 282, 26, 23),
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
