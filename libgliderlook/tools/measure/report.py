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
    ("window, right", "plain", 862, 38, 60, 28),
    ("window, below left", "plain", 38, 612, 20, 16),
    ("window, below right", "plain", 904, 612, 18, 16),
    ("window behind, right", "frames", 290, 38, 60, 28),
    ("close, hover", "hover-window-close", 896, 40, 24, 22),
    ("close, pressed", "press-window-close", 896, 40, 24, 22),
    ("minimize, pressed", "press-window-minimize", 862, 40, 24, 22),
    ("title", "plain", 434, 40, 60, 22),
    ("title of the window behind", "plain", 1006, 40, 56, 22),
    ("button, rest", "plain", 54, 122, 8, 26),
    ("button, rest, right", "plain", 129, 122, 8, 26),
    ("button, hover", "hover-button", 154, 122, 8, 26),
    ("button, on", "plain", 354, 122, 8, 26),
    ("button, on, right", "plain", 429, 122, 8, 26),
    ("button, disabled", "plain", 454, 122, 40, 26),
    ("button, default", "plain", 654, 122, 16, 26),
    ("button, focus", "focus-button", 54, 122, 24, 26),
    ("check, rest", "plain", 56, 159, 18, 17),
    ("check, hover", "hover-check", 156, 159, 18, 17),
    ("check, on", "plain", 356, 159, 18, 17),
    ("check, disabled on", "plain", 556, 159, 18, 17),
    ("check, mixed", "plain", 656, 159, 18, 17),
    ("check, focus", "focus-check", 54, 156, 60, 24),
    ("radio, rest", "plain", 56, 184, 18, 17),
    ("radio, hover", "hover-radio", 156, 184, 18, 17),
    ("radio, on", "plain", 356, 184, 18, 17),
    ("radio, mixed", "plain", 656, 184, 18, 17),
    ("entry, rest", "plain", 54, 212, 8, 27),
    ("entry, right", "plain", 128, 212, 8, 27),
    ("entry, disabled", "plain", 254, 212, 8, 27),
    ("entry, focus", "focus-edit", 154, 212, 8, 27),
    ("option, rest", "plain", 410, 212, 26, 27),
    ("option, hover", "hover-option", 410, 212, 26, 27),
    ("option, focus", "focus-option", 354, 212, 30, 27),
    ("option, disabled", "plain", 610, 212, 26, 27),
    ("combo", "plain", 620, 247, 36, 28),
    ("spin, rest", "plain", 698, 212, 18, 27),
    ("spin, hover", "hover-spin", 698, 212, 18, 27),
    ("spin, pressed", "press-spin", 698, 212, 18, 27),
    ("progress", "plain", 54, 247, 40, 22),
    ("progress, end", "plain", 132, 247, 14, 22),
    ("slider, rest", "plain", 54, 282, 72, 22),
    ("slider, end", "plain", 164, 282, 10, 22),
    ("slider, disabled", "plain", 314, 282, 72, 22),
    ("slider, hover", "hover-slider", 84, 282, 40, 22),
    ("slider, focus", "focus-slider", 54, 280, 40, 24),
    ("bar, above", "plain", 794, 252, 20, 64),
    ("bar, below", "plain", 794, 330, 20, 74),
    ("bar, thumb hover", "hover-bar", 794, 296, 20, 40),
    ("bar, button hover", "hover-bar-button", 794, 252, 20, 20),
    ("bar, button pressed", "press-bar-button", 794, 252, 20, 20),
    ("bar, empty", "plain", 844, 252, 20, 26),
    ("across, left", "plain", 54, 316, 20, 22),
    ("across, right", "plain", 186, 316, 20, 22),
    ("tabs", "plain", 54, 350, 120, 32),
    ("tabs, below", "plain", 222, 412, 124, 32),
    ("tabs, left", "plain", 392, 350, 54, 84),
    ("tabs, page corner", "plain", 208, 436, 9, 9),
    ("list head", "plain", 54, 452, 86, 30),
    ("list head hover", "hover-title", 54, 452, 20, 30),
    ("list head pressed", "press-title", 54, 452, 20, 30),
    ("list rows", "plain", 54, 478, 40, 66),
    ("list focus", "focus-list", 54, 476, 30, 26),
    ("list end", "plain", 244, 552, 14, 13),
    ("group", "plain", 272, 456, 56, 16),
    ("group, end", "plain", 386, 524, 12, 12),
    ("split", "plain", 464, 476, 20, 36),
    ("rule", "plain", 553, 450, 8, 8),
    ("status bar", "plain", 42, 600, 14, 26),
    ("menu bar and tool line", "plain", 42, 60, 24, 56),
    ("menu bar, hover", "hover-menubar", 44, 60, 46, 28),
    ("tool, hover", "hover-tool", 44, 84, 40, 32),
    ("tool, pressed", "press-tool", 44, 84, 40, 32),
    ("menu", "menu", 46, 82, 60, 114),
    ("menu, marked item chosen", "menu-check", 46, 82, 60, 46),
    ("menu, right", "menu-check", 156, 82, 20, 114),
    ("label, disabled", "plain", 612, 462, 40, 16),
    ("tool tip", "plain", 928, 418, 10, 28),
]


# name, picture, left, top, step to the right, step down, how many: the rims of
# the surfaces and the lanes, whose colors follow each other from line to line
LINES = [
    ("title bar, down", "plain", 300, 38, 0, 1, 26),
    ("title bar of the window behind, down", "frames", 300, 38, 0, 1, 26),
    ("left side, down", "plain", 42, 38, 0, 1, 102),
    ("left side, across", "plain", 38, 300, 1, 0, 10),
    ("right side, across", "plain", 912, 300, 1, 0, 10),
    ("lower side, down", "plain", 400, 616, 0, 1, 12),
    ("button, down", "plain", 72, 122, 0, 1, 26),
    ("button hover, down", "hover-button", 172, 122, 0, 1, 26),
    ("button on, down", "plain", 372, 122, 0, 1, 26),
    ("slider, down", "plain", 96, 282, 0, 1, 22),
    ("bar, down", "plain", 798, 290, 0, 1, 60),
    ("bar, across", "plain", 794, 320, 1, 0, 20),
    ("tab, down", "plain", 60, 352, 0, 1, 28),
    ("chosen tab, down", "plain", 93, 352, 0, 1, 28),
    ("menu item, down", "menu-check", 160, 104, 0, 1, 22),
    ("progress, down", "plain", 70, 247, 0, 1, 22),
    ("progress, full, down", "plain", 180, 247, 0, 1, 22),
    ("list head, down", "plain", 58, 452, 0, 1, 30),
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
        if not (directory / f"{source}.png").exists():
            continue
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
