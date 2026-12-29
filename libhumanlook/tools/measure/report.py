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
    ("window, left", "plain", 38, 38, 34, 26),
    ("window, right", "plain", 838, 38, 84, 26),
    ("window, below right", "plain", 896, 602, 26, 26),
    ("window behind, left", "plain", 928, 38, 34, 26),
    ("window behind, right", "plain", 1088, 38, 84, 26),
    ("window button hover", "hover-window-close", 892, 40, 26, 22),
    ("window button pressed", "press-window-close", 892, 40, 26, 22),
    ("button, rest", "plain", 53, 122, 8, 31),
    ("button, rest, right", "plain", 129, 122, 8, 31),
    ("button, hover", "hover-button", 153, 122, 8, 31),
    ("button, pressed", "plain", 253, 122, 8, 31),
    ("button, on", "plain", 353, 122, 8, 31),
    ("button, disabled", "plain", 453, 122, 8, 31),
    ("button, default", "plain", 653, 122, 8, 31),
    ("button, focus", "focus-button", 53, 122, 12, 31),
    ("check, rest", "plain", 55, 161, 18, 18),
    ("check, hover", "hover-check", 155, 161, 18, 18),
    ("check, pressed", "press-check", 155, 161, 18, 18),
    ("check, on", "plain", 355, 161, 18, 18),
    ("check, disabled", "plain", 455, 161, 18, 18),
    ("check, disabled on", "plain", 555, 161, 18, 18),
    ("check, mixed", "plain", 655, 161, 18, 18),
    ("check, focus", "focus-check", 55, 158, 60, 24),
    ("radio, rest", "plain", 55, 186, 18, 18),
    ("radio, hover", "hover-radio", 155, 186, 18, 18),
    ("radio, on", "plain", 355, 186, 18, 18),
    ("radio, disabled on", "plain", 555, 186, 18, 18),
    ("entry, rest", "plain", 53, 212, 8, 29),
    ("entry, right", "plain", 129, 212, 8, 29),
    ("entry, focus", "focus-edit", 153, 212, 8, 29),
    ("entry, disabled", "plain", 253, 212, 8, 29),
    ("option, rest", "plain", 405, 212, 32, 33),
    ("option, hover", "hover-option", 405, 212, 32, 33),
    ("option, focus", "focus-option", 453, 212, 84, 33),
    ("combo box", "plain", 505, 247, 32, 33),
    ("spin, rest", "plain", 679, 212, 24, 29),
    ("spin, pressed", "press-spin", 679, 212, 24, 29),
    ("spin, hover", "hover-spin", 679, 212, 24, 29),
    ("progress", "plain", 53, 247, 44, 24),
    ("slider, rest", "plain", 85, 282, 40, 24),
    ("slider, hover", "hover-slider", 85, 282, 40, 24),
    ("slider, focus", "focus-slider", 183, 282, 75, 24),
    ("slider, end", "plain", 53, 282, 10, 24),
    ("slider, disabled", "plain", 345, 282, 40, 24),
    ("upright", "plain", 665, 254, 20, 64),
    ("bar, above", "plain", 793, 252, 19, 24),
    ("bar, thumb", "plain", 793, 296, 19, 42),
    ("bar, thumb hover", "hover-bar", 793, 296, 19, 42),
    ("bar, thumb pressed", "press-bar", 793, 296, 19, 42),
    ("bar, button hover", "hover-bar-button", 793, 252, 19, 24),
    ("bar, button pressed", "press-bar-button", 818, 252, 19, 24),
    ("bar, empty", "plain", 843, 252, 19, 24),
    ("tabs", "plain", 53, 352, 72, 30),
    ("tabs, end", "plain", 112, 352, 60, 30),
    ("tabs, hover", "hover-tab", 53, 352, 72, 30),
    ("tabs, focus", "focus-tab", 84, 352, 42, 30),
    ("tabs, below", "plain", 223, 416, 72, 30),
    ("tabs, page corner", "plain", 205, 436, 12, 10),
    ("list head", "plain", 53, 452, 92, 30),
    ("list head hover", "hover-title", 53, 452, 30, 30),
    ("list head pressed", "press-title", 53, 452, 30, 30),
    ("list rows", "plain", 53, 478, 40, 64),
    ("list row hover", "hover-row", 53, 502, 40, 24),
    ("list end", "plain", 246, 540, 12, 26),
    ("group", "plain", 273, 454, 52, 14),
    ("split", "plain", 467, 470, 14, 50),
    ("rule", "plain", 553, 452, 8, 6),
    ("status grip", "plain", 896, 602, 20, 22),
    ("menu bar line", "plain", 44, 62, 8, 52),
    ("tool, hover", "hover-tool", 44, 84, 24, 31),
    ("tool, pressed", "press-tool", 62, 84, 24, 31),
    ("menu title open", "menu-check", 44, 60, 42, 28),
    ("menu, item", "menu-check", 44, 84, 34, 60),
    ("menu, radio, line", "menu-check", 44, 132, 34, 50),
    ("menu, right", "menu-check", 150, 84, 40, 130),
    ("menu title hover", "hover-menubar", 44, 60, 42, 28),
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
