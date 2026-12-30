#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints parts of the pictures run.sh has taken, a character for each pixel.

Usage: report.py <directory of the pictures>

Below each part stand the colors its characters mean, in the order in which they
appear. "x4" after a row stands for four rows like it. Then follow colors along
lines. Needs Pillow.
"""

import itertools
import pathlib
import string
import sys
import textwrap

from PIL import Image

# The most colors a part has; the others are "?"
SIGNS = ".#" + string.ascii_letters + string.digits + "+*-=/%&@$!"

# name, picture, left, top, width, height
PARTS = [
    ("window, left", "plain", 38, 38, 30, 26),
    ("window, right", "plain", 866, 38, 58, 26),
    ("window, below left", "plain", 38, 616, 12, 12),
    ("window, below right", "plain", 908, 616, 14, 12),
    ("window behind, left", "frames", 38, 38, 26, 26),
    ("window behind, right", "frames", 296, 38, 58, 26),
    ("window behind, below left", "frames", 38, 206, 12, 12),
    ("window button, hover", "hover-window-close", 896, 40, 24, 22),
    ("window button, pressed", "press-window-close", 896, 40, 24, 22),
    ("button, rest", "plain", 54, 122, 8, 27),
    ("button, rest, right", "plain", 128, 122, 8, 27),
    ("button, hover", "hover-button", 154, 122, 8, 27),
    ("button, on", "plain", 354, 122, 8, 27),
    ("button, on, right", "plain", 428, 122, 8, 27),
    ("button, disabled", "plain", 454, 122, 8, 27),
    ("button, disabled on", "plain", 554, 122, 8, 27),
    ("button, default", "plain", 654, 122, 10, 27),
    ("button, focus", "focus-button", 54, 122, 14, 27),
    ("check, rest", "plain", 55, 160, 14, 15),
    ("check, hover", "hover-check", 155, 160, 14, 15),
    ("check, on", "plain", 355, 160, 14, 15),
    ("check, disabled on", "plain", 555, 160, 14, 15),
    ("check, mixed", "plain", 655, 160, 14, 15),
    ("check, focus", "focus-check", 53, 156, 60, 23),
    ("radio, rest", "plain", 55, 185, 15, 15),
    ("radio, hover", "hover-radio", 155, 185, 15, 15),
    ("radio, on", "plain", 355, 185, 15, 15),
    ("radio, disabled on", "plain", 555, 185, 15, 15),
    ("entry, rest", "plain", 54, 212, 8, 25),
    ("entry, right", "plain", 128, 212, 8, 25),
    ("entry, focus", "focus-edit", 154, 212, 30, 25),
    ("entry, disabled", "plain", 254, 212, 8, 25),
    ("option, rest", "plain", 407, 212, 30, 29),
    ("option, hover", "hover-option", 407, 212, 30, 29),
    ("option, focus", "focus-option", 454, 212, 82, 29),
    ("combo box", "plain", 502, 247, 34, 29),
    ("combo", "plain", 622, 247, 34, 27),
    ("spin, rest", "plain", 690, 212, 26, 25),
    ("spin, hover", "hover-spin", 690, 212, 26, 25),
    ("spin, pressed", "press-spin", 690, 212, 26, 25),
    ("progress", "plain", 54, 247, 40, 22),
    ("progress, right", "plain", 236, 247, 10, 22),
    ("slider, rest", "plain", 54, 283, 72, 20),
    ("slider, right end", "plain", 164, 283, 12, 20),
    ("slider, hover", "hover-slider", 88, 283, 36, 20),
    ("slider, disabled", "plain", 348, 283, 36, 20),
    ("upright", "plain", 664, 275, 21, 40),
    ("bar, above", "plain", 794, 252, 17, 20),
    ("bar, thumb", "plain", 794, 298, 17, 42),
    ("bar, thumb hover", "hover-bar", 794, 298, 17, 42),
    ("bar, thumb pressed", "press-bar", 794, 298, 17, 42),
    ("bar, below", "plain", 794, 384, 17, 20),
    ("bar, button hover", "hover-bar-button", 794, 252, 17, 20),
    ("bar, button pressed", "press-bar-button", 794, 252, 17, 20),
    ("bar, empty", "plain", 844, 252, 17, 24),
    ("across, left", "plain", 54, 317, 90, 17),
    ("across, right", "plain", 180, 317, 26, 17),
    ("tabs", "plain", 54, 350, 124, 34),
    ("tabs, focus", "focus-tab", 86, 350, 48, 34),
    ("tabs, below", "plain", 224, 410, 124, 34),
    ("tabs, left", "plain", 394, 352, 54, 80),
    ("tabs, page corner", "plain", 206, 436, 10, 9),
    ("list head", "plain", 54, 452, 90, 28),
    ("list head hover", "hover-title", 54, 452, 30, 28),
    ("list head pressed", "press-title", 54, 452, 30, 28),
    ("list rows", "plain", 54, 478, 30, 66),
    ("list focus", "focus-list", 54, 476, 30, 26),
    ("list end", "plain", 244, 552, 14, 13),
    ("group", "plain", 272, 452, 54, 14),
    ("group, end", "plain", 388, 526, 8, 8),
    ("split", "plain", 466, 476, 14, 40),
    ("rule", "plain", 552, 450, 8, 8),
    ("disabled label", "plain", 614, 462, 36, 16),
    ("status bar", "plain", 44, 598, 12, 26),
    ("menu bar and tool line", "plain", 43, 59, 14, 58),
    ("tool, hover", "hover-tool", 45, 84, 36, 30),
    ("tool, pressed", "press-tool", 65, 84, 36, 30),
    ("menu", "menu", 45, 61, 128, 132),
    ("menu, marked item chosen", "menu-check", 46, 102, 46, 24),
    ("tool tip", "plain", 928, 418, 8, 8),
]


# name, picture, left, top, step to the right, step down, how many: the title
# bar is an image with more colors than there are characters
LINES = [
    ("title bar, down at the left", "plain", 48, 40, 0, 1, 22),
    ("title bar, down at the right", "plain", 700, 40, 0, 1, 22),
    ("title bar, upper row", "plain", 41, 42, 8, 0, 44),
    ("title bar, middle row", "plain", 41, 50, 8, 0, 44),
    ("title bar, lower row", "plain", 41, 57, 8, 0, 44),
    ("edge below", "plain", 41, 623, 8, 0, 44),
]


def report(directory):
    for name, source, left, top, width, height in PARTS:
        if not (directory / f"{source}.png").exists():
            continue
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
    for name, source, left, top, right, down, count in LINES:
        with Image.open(directory / f"{source}.png") as picture:
            image = picture.convert("RGB")
        print(f"{directory.name}: {name} ({source}, from {left}, {top})")
        colors = (image.getpixel((left + i * right, top + i * down))
                  for i in range(count))
        print(textwrap.fill(
            " ".join(f"{red:02X}{green:02X}{blue:02X}"
                     for red, green, blue in colors),
            width=79, initial_indent="  ", subsequent_indent="  "))


def main():
    for scheme in ("default", "green", "dark"):
        report(pathlib.Path(sys.argv[1]) / scheme)


if __name__ == "__main__":
    main()
