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
    ("window, left", "plain", 38, 38, 76, 28),
    ("window, right", "plain", 846, 38, 80, 28),
    ("window, below left", "plain", 38, 604, 26, 26),
    ("window, below right", "plain", 894, 604, 30, 26),
    ("window behind, left", "plain", 928, 38, 76, 28),
    ("window behind, right", "plain", 1096, 38, 80, 28),
    ("window behind, below left", "plain", 928, 146, 26, 26),
    ("window button hover", "hover-window-close", 896, 40, 26, 22),
    ("window button pressed", "press-window-close", 860, 40, 62, 22),
    ("window button zoom pressed", "press-window-zoom", 860, 40, 62, 22),
    ("window button minimize pressed", "press-window-minimize", 860, 40, 62, 22),
    ("button, rest", "plain", 54, 105, 8, 33),
    ("button, rest, right", "plain", 131, 105, 8, 33),
    ("button, hover", "hover-button", 154, 105, 8, 33),
    ("button, pressed", "plain", 254, 105, 8, 33),
    ("button, on", "plain", 354, 105, 8, 33),
    ("button, disabled", "plain", 454, 105, 8, 33),
    ("button, disabled text", "plain", 484, 114, 24, 14),
    ("button, default", "plain", 654, 105, 8, 33),
    ("button, focus", "focus-button", 54, 105, 14, 33),
    ("check, rest", "plain", 56, 146, 17, 17),
    ("check, hover", "hover-check", 156, 146, 17, 17),
    ("check, pressed", "press-check", 156, 146, 17, 17),
    ("check, on", "plain", 356, 146, 17, 17),
    ("check, disabled", "plain", 456, 146, 17, 17),
    ("check, disabled on", "plain", 556, 146, 17, 17),
    ("check, mixed", "plain", 656, 146, 17, 17),
    ("check, focus", "focus-check", 56, 142, 66, 25),
    ("radio, rest", "plain", 56, 171, 17, 17),
    ("radio, hover", "hover-radio", 156, 171, 17, 17),
    ("radio, on", "plain", 356, 171, 17, 17),
    ("radio, disabled on", "plain", 556, 171, 17, 17),
    ("entry, rest", "plain", 54, 195, 8, 29),
    ("entry, right", "plain", 131, 195, 8, 29),
    ("entry, focus", "focus-edit", 154, 195, 8, 29),
    ("entry, disabled", "plain", 254, 195, 8, 29),
    ("option, rest", "plain", 410, 195, 28, 35),
    ("option, hover", "hover-option", 410, 195, 28, 35),
    ("option, focus", "focus-option", 454, 195, 84, 35),
    ("combo box", "plain", 506, 230, 32, 35),
    ("combo", "plain", 624, 230, 34, 33),
    ("spin, rest", "plain", 682, 195, 22, 29),
    ("spin, pressed", "press-spin", 682, 195, 22, 29),
    ("spin, hover", "hover-spin", 682, 195, 22, 29),
    ("progress", "plain", 54, 230, 48, 24),
    ("progress, end", "plain", 142, 230, 6, 24),
    ("slider, rest", "plain", 86, 267, 46, 23),
    ("slider, hover", "hover-slider", 86, 267, 46, 23),
    ("slider, pressed", "press-slider", 86, 267, 46, 23),
    ("slider, focus", "focus-slider", 184, 265, 80, 27),
    ("slider, end", "plain", 54, 267, 12, 23),
    ("slider, disabled", "plain", 346, 267, 46, 23),
    ("upright", "plain", 664, 235, 26, 62),
    ("bar, above", "plain", 794, 235, 21, 28),
    ("bar, below", "plain", 794, 364, 21, 26),
    ("bar, thumb", "plain", 794, 282, 21, 44),
    ("bar, thumb hover", "hover-bar", 794, 282, 21, 44),
    ("bar, thumb pressed", "press-bar", 794, 282, 21, 44),
    ("bar, button hover", "hover-bar-button", 794, 235, 21, 22),
    ("bar, button pressed", "press-bar-button", 819, 235, 21, 22),
    ("bar, empty", "plain", 844, 235, 21, 28),
    ("bar, across", "plain", 54, 300, 90, 21),
    ("bar, across disabled", "plain", 394, 300, 90, 21),
    ("tabs", "plain", 54, 335, 76, 32),
    ("tabs, end", "plain", 120, 335, 60, 32),
    ("tabs, hover", "hover-tab", 54, 335, 42, 32),
    ("tabs, focus", "focus-tab", 88, 335, 42, 32),
    ("tabs, below", "plain", 224, 396, 76, 34),
    ("tabs, left", "plain", 394, 335, 52, 60),
    ("tabs, page corner", "plain", 206, 418, 12, 12),
    ("list head", "plain", 54, 435, 90, 34),
    ("list head hover", "hover-title", 54, 435, 30, 34),
    ("list head pressed", "press-title", 54, 435, 30, 34),
    ("list rows", "plain", 54, 466, 60, 66),
    ("list, focus", "focus-list", 54, 466, 60, 30),
    ("list end", "plain", 246, 530, 14, 20),
    ("group", "plain", 274, 435, 52, 22),
    ("split", "plain", 468, 464, 16, 28),
    ("rule", "plain", 554, 435, 8, 6),
    ("status", "plain", 44, 598, 14, 10),
    ("menu bar", "plain", 44, 60, 10, 34),
    ("tool, hover", "hover-tool", 44, 81, 34, 20),
    ("tool, pressed", "press-tool", 44, 81, 34, 20),
    ("menu title open", "menu-check", 44, 60, 42, 28),
    ("menu title hover", "hover-menubar", 44, 60, 42, 26),
    ("menu, item", "menu-check", 44, 80, 44, 62),
    ("menu, line", "menu-check", 44, 138, 44, 24),
    ("menu, right", "menu-check", 160, 80, 26, 120),
    ("menu, disabled", "menu-check", 60, 176, 60, 26),
    ("tool tip", "plain", 928, 418, 16, 28),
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
