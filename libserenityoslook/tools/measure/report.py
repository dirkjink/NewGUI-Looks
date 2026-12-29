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
    ("window, left", "plain", 12, 12, 60, 32),
    ("window, title's end", "plain", 60, 18, 48, 22),
    ("window, right", "plain", 926, 12, 60, 32),
    ("window, below left", "plain", 12, 640, 20, 26),
    ("window, below right", "plain", 970, 640, 30, 36),
    ("window behind, right", "inactive", 926, 12, 60, 24),
    ("window behind, title", "inactive", 60, 18, 48, 22),
    ("window button hover", "close-over", 926, 12, 60, 24),
    ("window button pressed", "close-down", 926, 12, 60, 24),
    ("button, rest", "plain", 28, 68, 14, 26),
    ("button, rest, right", "plain", 118, 68, 14, 26),
    ("button, hover", "button-over", 28, 68, 14, 26),
    ("button, pressed", "button-down", 28, 68, 14, 26),
    ("button, disabled", "plain", 28, 98, 50, 26),
    ("button, on", "plain", 28, 128, 14, 26),
    ("button, default", "plain", 28, 158, 14, 26),
    ("button, focus", "plain", 28, 188, 14, 26),
    ("button, focus, right", "plain", 118, 188, 14, 26),
    ("flat, hover", "flat-over", 28, 218, 14, 26),
    ("flat, pressed", "flat-down", 28, 218, 14, 26),
    ("flat, on", "plain", 28, 248, 14, 26),
    ("check, rest", "plain", 148, 72, 17, 17),
    ("check, hover", "check-over", 148, 72, 17, 17),
    ("check, pressed", "check-down", 148, 72, 17, 17),
    ("check, on", "plain", 148, 98, 17, 17),
    ("check, disabled", "plain", 148, 124, 17, 17),
    ("check, disabled on", "plain", 148, 150, 17, 17),
    ("check, focus", "check-focus", 146, 94, 60, 26),
    ("radio, rest", "plain", 250, 72, 17, 17),
    ("radio, hover", "radio-over", 250, 72, 17, 17),
    ("radio, on", "plain", 250, 98, 17, 17),
    ("radio, disabled on", "plain", 250, 150, 17, 17),
    ("field, rest", "plain", 148, 178, 12, 26),
    ("field, right", "plain", 230, 178, 12, 26),
    ("field, focus", "field-focus", 148, 178, 30, 26),
    ("field, disabled", "plain", 248, 178, 12, 26),
    ("spin, rest", "plain", 214, 208, 28, 26),
    ("spin, hover", "spin-over", 214, 208, 28, 26),
    ("spin, pressed", "spin-down", 214, 208, 28, 26),
    ("spin, disabled", "plain", 314, 208, 28, 26),
    ("drop-down, rest", "plain", 214, 238, 28, 26),
    ("drop-down, hover", "combo-over", 214, 238, 28, 26),
    ("drop-down, pressed", "combo-down", 214, 238, 28, 26),
    ("drop-down, disabled", "plain", 314, 238, 28, 26),
    ("drop-down, open", "list-open", 146, 264, 98, 68),
    ("progress, empty", "plain", 358, 68, 10, 26),
    ("progress, half", "plain", 430, 98, 20, 26),
    ("progress, full, left", "plain", 358, 128, 14, 26),
    ("progress, full, right", "plain", 530, 128, 12, 26),
    ("slider, start", "plain", 358, 160, 18, 22),
    ("slider, rest", "plain", 420, 188, 24, 22),
    ("slider, hover", "slider-over", 420, 188, 24, 22),
    ("slider, disabled", "plain", 488, 216, 24, 22),
    ("slider, upright", "plain", 558, 126, 26, 14),
    ("bar, start", "plain", 358, 248, 24, 20),
    ("bar, thumb", "plain", 402, 248, 12, 20),
    ("bar, thumb hover", "thumb-over", 402, 248, 12, 20),
    ("bar, thumb pressed", "thumb-down", 402, 248, 12, 20),
    ("bar, end", "plain", 520, 248, 22, 20),
    ("bar, arrow hover", "arrow-over", 358, 248, 24, 20),
    ("bar, arrow pressed", "arrow-down", 358, 248, 24, 20),
    ("bar, nothing to scroll", "plain", 358, 272, 24, 20),
    ("bar, upright", "plain", 598, 68, 20, 24),
    ("bar, upright, thumb", "plain", 598, 116, 20, 22),
    ("bar, upright, end", "plain", 598, 210, 20, 22),
    ("tabs", "plain", 628, 66, 52, 32),
    ("tabs, chosen", "plain", 668, 66, 64, 32),
    ("tabs, last", "plain", 720, 66, 52, 32),
    ("tabs, hover", "tab-over", 628, 66, 50, 32),
    ("tabs, below", "plain", 626, 210, 104, 34),
    ("page, right", "plain", 948, 86, 14, 12),
    ("page, below", "plain", 948, 150, 14, 14),
    ("group", "plain", 626, 246, 60, 20),
    ("group, corner", "plain", 780, 300, 14, 14),
    ("tree", "plain", 28, 330, 50, 80),
    ("column titles", "plain", 232, 328, 60, 22),
    ("column title hover", "title-over", 232, 328, 60, 22),
    ("column title pressed", "title-down", 232, 328, 60, 22),
    ("rows", "plain", 230, 380, 40, 40),
    ("rows, focus", "table-focus", 230, 410, 40, 40),
    ("splitter", "plain", 226, 440, 12, 44),
    ("splitter, hover", "splitter-over", 226, 440, 12, 44),
    ("status bar", "plain", 484, 598, 16, 22),
    ("status bar, corner", "plain", 954, 598, 32, 24),
    ("menu title, open", "menu", 18, 40, 60, 22),
    ("menu, left", "menu", 18, 58, 44, 142),
    ("menu, right", "menu", 196, 58, 32, 60),
    ("menu item", "menu-item", 18, 60, 16, 28),
    ("menu item, right", "menu-item", 190, 60, 22, 28),
    ("menu item, disabled", "menu-disabled", 18, 84, 60, 26),
    ("menu item, submenu", "menu-sub", 180, 174, 60, 40),
    ("tool tip", "tip", 78, 210, 80, 24),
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
    for scheme in ("Default", "Dark"):
        report(pathlib.Path(sys.argv[1]) / scheme)


if __name__ == "__main__":
    main()
