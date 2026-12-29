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
    ("window, right", "plain", 846, 38, 76, 26),
    ("window, below right", "plain", 896, 602, 26, 26),
    ("window behind, left", "plain", 928, 38, 34, 26),
    ("window behind, right", "plain", 1108, 38, 64, 26),
    ("window button hover", "hover-window-close", 896, 40, 22, 22),
    ("window button pressed", "press-window-close", 896, 40, 22, 22),
    ("button, rest", "plain", 53, 120, 8, 29),
    ("button, rest, right", "plain", 129, 120, 8, 29),
    ("button, hover", "hover-button", 153, 120, 8, 29),
    ("button, pressed", "plain", 253, 120, 8, 29),
    ("button, on", "plain", 353, 120, 8, 29),
    ("button, disabled", "plain", 453, 120, 8, 29),
    ("button, default", "plain", 653, 120, 8, 29),
    ("button, focus", "focus-button", 53, 120, 12, 29),
    ("check, rest", "plain", 55, 159, 17, 17),
    ("check, hover", "hover-check", 155, 159, 17, 17),
    ("check, pressed", "press-check", 155, 159, 17, 17),
    ("check, on", "plain", 355, 159, 17, 17),
    ("check, disabled", "plain", 455, 159, 17, 17),
    ("check, disabled on", "plain", 555, 159, 17, 17),
    ("check, mixed", "plain", 655, 159, 17, 17),
    ("check, focus", "focus-check", 55, 156, 60, 22),
    ("radio, rest", "plain", 55, 184, 17, 17),
    ("radio, hover", "hover-radio", 155, 184, 17, 17),
    ("radio, on", "plain", 355, 184, 17, 17),
    ("radio, disabled on", "plain", 555, 184, 17, 17),
    ("entry, rest", "plain", 53, 210, 8, 27),
    ("entry, right", "plain", 129, 210, 8, 27),
    ("entry, focus", "focus-edit", 153, 210, 8, 27),
    ("entry, disabled", "plain", 253, 210, 8, 27),
    ("option, rest", "plain", 405, 210, 32, 31),
    ("option, hover", "hover-option", 405, 210, 32, 31),
    ("option, focus", "focus-option", 453, 210, 84, 31),
    ("combo box", "plain", 505, 245, 32, 32),
    ("spin, rest", "plain", 694, 210, 24, 27),
    ("spin, pressed", "press-spin", 694, 210, 24, 27),
    ("spin, hover", "hover-spin", 694, 210, 24, 27),
    ("progress", "plain", 53, 245, 44, 24),
    ("slider, rest", "plain", 85, 280, 40, 24),
    ("slider, hover", "hover-slider", 85, 280, 40, 24),
    ("slider, focus", "focus-slider", 183, 280, 75, 24),
    ("slider, end", "plain", 53, 280, 10, 24),
    ("slider, disabled", "plain", 345, 280, 40, 24),
    ("upright", "plain", 665, 250, 20, 64),
    ("bar, above", "plain", 793, 250, 19, 24),
    ("bar, thumb", "plain", 793, 296, 19, 42),
    ("bar, thumb hover", "hover-bar", 793, 296, 19, 42),
    ("bar, thumb pressed", "press-bar", 793, 296, 19, 42),
    ("bar, button hover", "hover-bar-button", 793, 250, 19, 24),
    ("bar, button pressed", "press-bar-button", 818, 250, 19, 24),
    ("bar, empty", "plain", 843, 250, 19, 24),
    ("tabs", "plain", 53, 350, 72, 30),
    ("tabs, end", "plain", 112, 350, 60, 30),
    ("tabs, hover", "hover-tab", 53, 350, 72, 30),
    ("tabs, focus", "focus-tab", 84, 350, 42, 30),
    ("tabs, below", "plain", 223, 414, 72, 30),
    ("tabs, page corner", "plain", 205, 434, 12, 10),
    ("list head", "plain", 53, 450, 92, 30),
    ("list head hover", "hover-title", 53, 450, 30, 30),
    ("list head pressed", "press-title", 53, 450, 30, 30),
    ("list rows", "plain", 53, 476, 40, 64),
    ("list row hover", "hover-row", 53, 500, 40, 24),
    ("list end", "plain", 246, 540, 12, 26),
    ("group", "plain", 273, 452, 52, 14),
    ("split", "plain", 467, 480, 14, 28),
    ("rule", "plain", 553, 450, 8, 6),
    ("status grip", "plain", 896, 600, 20, 22),
    ("menu bar line", "plain", 44, 80, 8, 36),
    ("tool, hover", "hover-tool", 44, 84, 24, 29),
    ("tool, pressed", "press-tool", 62, 84, 24, 29),
    ("menu title open", "menu-check", 44, 58, 42, 30),
    ("menu, item", "menu-check", 44, 108, 34, 30),
    ("menu, radio, line", "menu-check", 44, 136, 34, 34),
    ("menu, right", "menu-check", 150, 108, 26, 112),
    ("menu title hover", "hover-menubar", 44, 58, 42, 28),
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
    for scheme in ("default", "buttons", "green", "dark"):
        report(pathlib.Path(sys.argv[1]) / scheme)


if __name__ == "__main__":
    main()
