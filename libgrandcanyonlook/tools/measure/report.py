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
    ("window, streaks", "plain", 600, 38, 40, 22),
    ("window, right", "plain", 855, 38, 64, 24),
    ("window, below left", "plain", 38, 612, 10, 14),
    ("window behind, right", "frames", 300, 38, 64, 24),
    ("close, pressed", "press-window-close", 895, 40, 22, 20),
    ("maximize, pressed", "press-window-zoom", 877, 40, 22, 20),
    ("minimize, pressed", "press-window-minimize", 859, 40, 22, 20),
    ("button, rest", "plain", 52, 122, 18, 27),
    ("button, rest, right", "plain", 123, 122, 12, 27),
    ("button, hover", "hover-button", 152, 122, 18, 27),
    ("button, hover, right", "hover-button", 223, 122, 12, 27),
    ("button, on", "plain", 352, 122, 18, 27),
    ("button, on, right", "plain", 423, 122, 12, 27),
    ("button, disabled", "plain", 452, 122, 18, 27),
    ("button, default", "plain", 652, 122, 18, 29),
    ("button, focus", "focus-button", 52, 122, 18, 27),
    ("check, rest", "plain", 53, 160, 18, 17),
    ("check, hover", "hover-check", 153, 160, 18, 17),
    ("check, on", "plain", 353, 160, 18, 17),
    ("check, disabled on", "plain", 553, 160, 18, 17),
    ("check, mixed", "plain", 653, 160, 18, 17),
    ("check, focus", "focus-check", 51, 156, 60, 25),
    ("radio, rest", "plain", 53, 185, 18, 17),
    ("radio, on", "plain", 353, 185, 18, 17),
    ("entry, rest", "plain", 52, 212, 8, 25),
    ("entry, right", "plain", 126, 212, 8, 25),
    ("entry, focus", "focus-edit", 152, 212, 30, 25),
    ("entry, disabled", "plain", 252, 212, 8, 25),
    ("option, rest", "plain", 405, 212, 29, 29),
    ("option, hover", "hover-option", 405, 212, 29, 29),
    ("option, disabled", "plain", 605, 212, 29, 29),
    ("combo box", "plain", 500, 247, 34, 29),
    ("combo", "plain", 620, 247, 34, 27),
    ("spin, rest", "plain", 680, 212, 22, 25),
    ("progress", "plain", 52, 247, 44, 22),
    ("slider, rest", "plain", 82, 283, 44, 20),
    ("slider, disabled", "plain", 342, 283, 44, 20),
    ("bar, above", "plain", 792, 252, 18, 20),
    ("bar, thumb", "plain", 792, 298, 18, 42),
    ("bar, thumb hover", "hover-bar", 792, 298, 18, 42),
    ("bar, below", "plain", 792, 384, 18, 20),
    ("bar, button hover", "hover-bar-button", 792, 252, 18, 20),
    ("bar, button pressed", "press-bar-button", 792, 252, 18, 20),
    ("bar, empty", "plain", 842, 252, 18, 22),
    ("across, left", "plain", 52, 317, 54, 18),
    ("across, right", "plain", 180, 317, 24, 18),
    ("tabs", "plain", 52, 350, 118, 32),
    ("tabs, below", "plain", 222, 410, 118, 34),
    ("tabs, left", "plain", 392, 352, 52, 80),
    ("tabs, page corner", "plain", 205, 436, 10, 9),
    ("list head", "plain", 52, 452, 90, 28),
    ("list head hover", "hover-title", 52, 452, 30, 28),
    ("list head pressed", "press-title", 52, 452, 30, 28),
    ("list rows", "plain", 52, 478, 30, 66),
    ("list focus", "focus-list", 52, 476, 30, 26),
    ("list end", "plain", 242, 552, 14, 13),
    ("group", "plain", 270, 456, 54, 16),
    ("split", "plain", 464, 476, 14, 40),
    ("rule", "plain", 550, 450, 8, 8),
    ("status bar", "plain", 42, 598, 12, 22),
    ("menu bar and tool line", "plain", 41, 57, 14, 56),
    ("tool, hover", "hover-tool", 43, 84, 36, 30),
    ("tool, pressed", "press-tool", 53, 84, 34, 30),
    ("menu", "menu", 41, 57, 130, 132),
    ("menu, marked item chosen", "menu-check", 44, 100, 46, 24),
    ("tool tip", "plain", 928, 418, 8, 8),
]


# name, picture, left, top, step to the right, step down, how many: the rims of
# the surfaces and the lanes, whose colors follow each other from line to line
LINES = [
    ("title bar, down", "plain", 400, 40, 0, 1, 19),
    ("title bar, across", "plain", 600, 49, 1, 0, 24),
    ("button, down", "plain", 93, 123, 0, 1, 25),
    ("button, across", "plain", 53, 136, 1, 0, 80),
    ("button hover, down", "hover-button", 193, 123, 0, 1, 25),
    ("button hover, across", "hover-button", 153, 136, 1, 0, 80),
    ("button on, down", "plain", 393, 123, 0, 1, 25),
    ("button on, across", "plain", 353, 136, 1, 0, 80),
    ("slider, down", "plain", 104, 285, 0, 1, 16),
    ("slider, across", "plain", 87, 293, 1, 0, 35),
    ("bar, down", "plain", 800, 300, 0, 1, 37),
    ("bar, across", "plain", 793, 318, 1, 0, 16),
    ("tab, across", "plain", 54, 374, 1, 0, 34),
    ("chosen tab, across", "plain", 86, 374, 1, 0, 38),
    ("menu item, down", "menu-check", 145, 104, 0, 1, 20),
    ("slider lane at its beginning, down", "plain", 90, 285, 0, 1, 16),
    ("slider lane at its end, down", "plain", 165, 285, 0, 1, 16),
    ("progress, down", "plain", 60, 248, 0, 1, 20),
    ("tab, down", "plain", 58, 352, 0, 1, 28),
    ("chosen tab, down", "plain", 93, 352, 0, 1, 28),
    ("check on, down", "plain", 361, 162, 0, 1, 13),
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
