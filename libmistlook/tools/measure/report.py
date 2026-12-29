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
    ("window, left", "plain", 38, 38, 26, 24),
    ("window, right", "plain", 850, 38, 64, 24),
    ("window, below left", "plain", 38, 612, 10, 14),
    ("window, below right", "plain", 890, 600, 24, 26),
    ("window behind, left", "plain", 928, 38, 22, 24),
    ("window behind, right", "plain", 1108, 38, 56, 24),
    ("window behind, below", "plain", 928, 156, 10, 10),
    ("window button hover", "hover-window-close", 890, 38, 24, 24),
    ("window button pressed", "press-window-close", 890, 38, 24, 24),
    ("button, rest", "plain", 51, 115, 8, 23),
    ("button, rest, right", "plain", 123, 115, 8, 23),
    ("button, hover", "hover-button", 151, 115, 8, 23),
    ("button, pressed", "press-button", 151, 115, 12, 23),
    ("button, on", "plain", 351, 115, 8, 23),
    ("button, disabled", "plain", 451, 115, 8, 23),
    ("button, default", "plain", 651, 115, 8, 25),
    ("check, rest", "plain", 51, 152, 13, 13),
    ("check, hover", "hover-check", 151, 152, 13, 13),
    ("check, on", "plain", 351, 152, 13, 13),
    ("check, disabled on", "plain", 551, 152, 13, 13),
    ("check, mixed", "plain", 651, 152, 13, 13),
    ("check, focus", "focus-check", 51, 150, 60, 19),
    ("radio, rest", "plain", 51, 177, 16, 16),
    ("radio, hover", "hover-radio", 151, 177, 16, 16),
    ("radio, pressed", "press-radio", 151, 177, 16, 16),
    ("radio, on", "plain", 351, 177, 16, 16),
    ("radio, disabled on", "plain", 551, 177, 16, 16),
    ("entry, rest", "plain", 51, 205, 8, 21),
    ("entry, focus", "focus-edit", 151, 205, 30, 21),
    ("entry, disabled", "plain", 251, 205, 8, 21),
    ("option, rest", "plain", 405, 205, 28, 25),
    ("option, hover", "hover-option", 405, 205, 28, 25),
    ("option, focus", "focus-option", 451, 205, 80, 25),
    ("option, disabled", "plain", 605, 205, 28, 25),
    ("combo box", "plain", 505, 240, 28, 25),
    ("combo", "plain", 620, 240, 32, 23),
    ("spin, rest", "plain", 694, 205, 18, 21),
    ("spin, hover", "hover-spin", 694, 205, 18, 21),
    ("spin, pressed", "press-spin", 694, 205, 18, 21),
    ("spin, disabled", "plain", 894, 205, 17, 21),
    ("progress", "plain", 51, 240, 44, 20),
    ("slider, rest", "plain", 82, 275, 40, 19),
    ("slider, hover", "hover-slider", 82, 275, 40, 19),
    ("slider, focus", "focus-slider", 181, 275, 120, 19),
    ("slider, disabled", "plain", 342, 275, 40, 19),
    ("upright", "plain", 661, 280, 19, 30),
    ("bar, above", "plain", 791, 245, 15, 20),
    ("bar, thumb", "plain", 791, 290, 15, 42),
    ("bar, thumb hover", "hover-bar", 791, 290, 15, 42),
    ("bar, thumb pressed", "press-bar", 791, 290, 15, 42),
    ("bar, below", "plain", 791, 375, 15, 20),
    ("bar, button hover", "hover-bar-button", 791, 245, 15, 20),
    ("bar, button pressed", "press-bar-button", 816, 245, 15, 20),
    ("bar, empty", "plain", 841, 245, 15, 22),
    ("across, left", "plain", 51, 310, 54, 15),
    ("across, right", "plain", 180, 310, 21, 15),
    ("tabs", "plain", 51, 345, 112, 28),
    ("tabs, focus", "focus-tab", 84, 345, 32, 28),
    ("tabs, below", "plain", 221, 406, 112, 30),
    ("tabs, left", "plain", 391, 345, 50, 75),
    ("tabs, page corner", "plain", 205, 430, 8, 6),
    ("list head", "plain", 51, 445, 90, 26),
    ("list head hover", "hover-title", 51, 445, 30, 26),
    ("list head pressed", "press-title", 51, 445, 30, 26),
    ("list rows", "plain", 51, 470, 30, 60),
    ("list focus", "focus-list", 51, 467, 30, 26),
    ("list end", "plain", 240, 545, 12, 11),
    ("group", "plain", 271, 445, 50, 14),
    ("split", "plain", 464, 475, 12, 20),
    ("rule", "plain", 549, 443, 8, 5),
    ("status grip", "plain", 896, 600, 16, 20),
    ("menu bar and tool line", "plain", 41, 58, 8, 50),
    ("tool, hover", "hover-tool", 41, 80, 34, 25),
    ("tool, pressed", "press-tool", 41, 80, 34, 25),
    ("menu", "menu", 41, 58, 130, 132),
    ("menu, marked item chosen", "menu-check", 41, 100, 26, 22),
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
