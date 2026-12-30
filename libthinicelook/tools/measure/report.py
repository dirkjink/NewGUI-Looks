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
    ("button, rest", "plain", 54, 123, 8, 23),
    ("button, rest, right", "plain", 126, 123, 8, 23),
    ("button, hover", "hover-button", 154, 123, 8, 23),
    ("button, pressed", "press-button", 154, 123, 12, 23),
    ("button, on", "plain", 354, 123, 8, 23),
    ("button, disabled", "plain", 454, 123, 8, 23),
    ("button, default", "plain", 654, 123, 8, 25),
    ("check, rest", "plain", 54, 160, 13, 13),
    ("check, hover", "hover-check", 154, 160, 13, 13),
    ("check, on", "plain", 354, 160, 13, 13),
    ("check, disabled on", "plain", 554, 160, 13, 13),
    ("check, mixed", "plain", 654, 160, 13, 13),
    ("check, focus", "focus-check", 54, 158, 60, 19),
    ("radio, rest", "plain", 54, 185, 16, 16),
    ("radio, hover", "hover-radio", 154, 185, 16, 16),
    ("radio, pressed", "press-radio", 154, 185, 16, 16),
    ("radio, on", "plain", 354, 185, 16, 16),
    ("radio, disabled on", "plain", 554, 185, 16, 16),
    ("entry, rest", "plain", 54, 213, 8, 21),
    ("entry, focus", "focus-edit", 154, 213, 30, 21),
    ("entry, disabled", "plain", 254, 213, 8, 21),
    ("option, rest", "plain", 408, 213, 28, 25),
    ("option, hover", "hover-option", 408, 213, 28, 25),
    ("option, focus", "focus-option", 454, 213, 80, 25),
    ("option, disabled", "plain", 608, 213, 28, 25),
    ("combo box", "plain", 508, 248, 28, 25),
    ("combo", "plain", 623, 248, 32, 23),
    ("spin, rest", "plain", 697, 213, 18, 21),
    ("spin, hover", "hover-spin", 697, 213, 18, 21),
    ("spin, pressed", "press-spin", 697, 213, 18, 21),
    ("spin, disabled", "plain", 897, 213, 17, 21),
    ("progress", "plain", 54, 248, 44, 20),
    ("slider, rest", "plain", 85, 283, 40, 19),
    ("slider, hover", "hover-slider", 85, 283, 40, 19),
    ("slider, focus", "focus-slider", 184, 283, 120, 19),
    ("slider, disabled", "plain", 345, 283, 40, 19),
    ("upright", "plain", 664, 288, 19, 30),
    ("bar, above", "plain", 794, 253, 15, 20),
    ("bar, thumb", "plain", 794, 298, 15, 42),
    ("bar, thumb hover", "hover-bar", 794, 298, 15, 42),
    ("bar, thumb pressed", "press-bar", 794, 298, 15, 42),
    ("bar, below", "plain", 794, 383, 15, 20),
    ("bar, button hover", "hover-bar-button", 794, 253, 15, 20),
    ("bar, button pressed", "press-bar-button", 819, 253, 15, 20),
    ("bar, empty", "plain", 844, 253, 15, 22),
    ("across, left", "plain", 54, 318, 54, 15),
    ("across, right", "plain", 183, 318, 21, 15),
    ("tabs", "plain", 54, 353, 112, 28),
    ("tabs, focus", "focus-tab", 87, 353, 32, 28),
    ("tabs, below", "plain", 224, 414, 112, 30),
    ("tabs, left", "plain", 394, 353, 50, 75),
    ("tabs, page corner", "plain", 208, 438, 8, 6),
    ("list head", "plain", 54, 453, 90, 26),
    ("list head hover", "hover-title", 54, 453, 30, 26),
    ("list head pressed", "press-title", 54, 453, 30, 26),
    ("list rows", "plain", 54, 478, 30, 60),
    ("list focus", "focus-list", 54, 475, 30, 26),
    ("list end", "plain", 243, 553, 12, 11),
    ("group", "plain", 274, 453, 50, 14),
    ("split", "plain", 467, 483, 12, 20),
    ("rule", "plain", 552, 451, 8, 5),
    ("status grip", "plain", 899, 608, 16, 20),
    ("menu bar and tool line", "plain", 44, 66, 8, 50),
    ("tool, hover", "hover-tool", 44, 88, 34, 25),
    ("tool, pressed", "press-tool", 44, 88, 34, 25),
    ("menu", "menu", 44, 66, 130, 132),
    ("menu, marked item chosen", "menu-check", 44, 108, 26, 22),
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
