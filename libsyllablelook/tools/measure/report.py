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
    ("window, left", "frames", 54, 34, 30, 30),
    ("window, right", "frames", 256, 34, 112, 30),
    ("window, below left", "frames", 54, 202, 12, 14),
    ("window, below right", "frames", 354, 202, 12, 14),
    ("window behind, right", "frames", 156, 514, 112, 30),
    ("window behind, below right", "frames", 250, 634, 16, 12),
    ("window without the button that closes", "frames", 660, 194, 112, 24),
    ("window that keeps its size", "frames", 660, 34, 112, 24),
    ("close, held", "close-down", 336, 39, 24, 18),
    ("zoom, held", "zoom-down", 309, 39, 24, 18),
    ("minimize, held", "depth-down", 284, 39, 24, 18),
    ("menu button", "frames", 56, 36, 30, 24),
    ("close of the window behind, held", "behind-close-down", 236, 519, 24, 18),
    ("button", "plain", 40, 100, 80, 24),
    ("button, held", "button-down", 40, 100, 80, 24),
    ("button, disabled", "plain", 140, 100, 80, 24),
    ("button, default", "plain", 240, 100, 80, 24),
    ("button, on", "plain", 340, 100, 80, 24),
    ("check, off", "plain", 40, 140, 20, 20),
    ("check, held", "check-down", 40, 140, 20, 20),
    ("check, on", "plain", 160, 140, 20, 20),
    ("check, disabled on", "plain", 400, 140, 20, 20),
    ("radio, off", "plain", 40, 166, 20, 20),
    ("radio, held", "radio-down", 40, 166, 20, 20),
    ("radio, on", "plain", 160, 166, 20, 20),
    ("radio, disabled on", "plain", 400, 166, 20, 20),
    ("field", "plain", 40, 196, 100, 22),
    ("field, focus", "field-focus", 40, 196, 100, 22),
    ("field, disabled", "plain", 160, 196, 100, 22),
    ("spinner", "plain", 400, 196, 70, 22),
    ("spinner, held above", "spin-up-down", 450, 196, 20, 22),
    ("spinner, held below", "spin-down-down", 450, 196, 20, 22),
    ("spinner, disabled", "plain", 480, 196, 70, 22),
    ("drop-down", "plain", 40, 230, 100, 22),
    ("drop-down, open", "drop-open", 40, 230, 100, 80),
    ("drop-down, disabled", "plain", 160, 230, 100, 22),
    ("slider", "plain", 40, 264, 120, 30),
    ("slider, triangle", "plain", 170, 264, 120, 30),
    ("slider, diamond", "plain", 300, 264, 120, 30),
    ("slider, disabled", "plain", 430, 264, 120, 30),
    ("slider, held", "slider-down", 80, 264, 40, 30),
    ("slider, upright", "plain", 570, 100, 30, 120),
    ("progress, empty", "plain", 40, 306, 20, 18),
    ("progress, half", "plain", 218, 306, 24, 18),
    ("progress, full", "plain", 400, 306, 20, 18),
    ("bar, above", "plain", 620, 100, 16, 60),
    ("bar, below", "plain", 620, 160, 16, 140),
    ("bar, button held", "bar-up-down", 620, 100, 16, 30),
    ("bar, thumb held", "bar-down", 620, 160, 16, 60),
    ("bar, nothing to scroll", "plain", 650, 100, 16, 40),
    ("bar, disabled", "plain", 680, 100, 16, 40),
    ("bar, across", "plain", 440, 306, 160, 16),
    ("tabs", "plain", 40, 340, 140, 32),
    ("tabs, page corner", "plain", 288, 460, 14, 12),
    ("tab, held", "tab-down", 40, 340, 60, 32),
    ("group", "plain", 320, 340, 60, 20),
    ("group, end", "plain", 448, 430, 14, 14),
    ("rule across", "plain", 320, 454, 12, 8),
    ("rule upright", "plain", 468, 340, 8, 8),
    ("list head", "plain", 40, 490, 40, 24),
    ("list head, held", "column-down", 40, 490, 40, 24),
    ("chosen row", "plain", 40, 510, 60, 40),
    ("list end", "plain", 280, 600, 22, 22),
    ("tree", "plain", 320, 490, 60, 70),
    ("tree, closed", "latch-closed", 320, 490, 60, 70),
    ("splitter", "plain", 604, 540, 14, 12),
    ("status bar", "plain", 20, 660, 230, 20),
    ("menu bar", "plain", 20, 60, 100, 24),
    ("menu", "menu-0", 24, 78, 130, 110),
    ("menu, marked item chosen", "menu-2", 24, 78, 130, 110),
    ("menu, right", "menu-more", 100, 140, 130, 50),
]
# Where each step of the key Tab has gone: the green line of the focus
FOCUS = (0, 204, 0)

# name, picture, left, top, step to the right, step down, how many: lines whose
# colors follow each other
LINES = [
    ("title bar, down", "frames", 250, 34, 0, 1, 30),
    ("title bar of the window behind, down", "frames", 150, 514, 0, 1, 30),
    ("left side, across", "frames", 54, 100, 1, 0, 10),
    ("right side, across", "frames", 358, 100, 1, 0, 10),
    ("lower side, down", "frames", 200, 208, 0, 1, 10),
    ("close, first column", "frames", 336, 39, 0, 1, 18),
    ("close, second column", "frames", 337, 39, 0, 1, 18),
    ("close, inside", "frames", 339, 39, 0, 1, 18),
    ("close held, first column", "close-down", 336, 39, 0, 1, 18),
    ("close held, second column", "close-down", 337, 39, 0, 1, 18),
    ("close held, inside", "close-down", 339, 39, 0, 1, 18),
    ("close behind, first column", "frames", 236, 519, 0, 1, 18),
    ("close behind, second column", "frames", 237, 519, 0, 1, 18),
    ("close behind, inside", "frames", 239, 519, 0, 1, 18),
    ("own colors: title bar", "marked-frames", 250, 34, 0, 1, 30),
    ("own colors: button", "marked-controls", 60, 98, 0, 1, 28),
    ("own colors: menu bar", "marked-controls", 300, 58, 0, 1, 24),
    ("own colors: progress", "marked-controls", 410, 304, 0, 1, 22),
    ("own colors: bar", "marked-controls", 616, 130, 1, 0, 24),
    ("own colors: list head", "marked-controls", 100, 488, 0, 1, 50),
]


def report(directory):
    for name, source, left, top, width, height in PARTS:
        with Image.open(directory / f"{source}.png") as picture:
            image = picture.convert("RGB")
        print(f"{name} ({source}, from {left}, {top})")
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
        print(f"{name} ({source}, from {left}, {top})")
        colors = (image.getpixel((left + i * right, top + i * down))
                  for i in range(count))
        print(textwrap.fill(
            " ".join(f"{red:02X}{green:02X}{blue:02X}"
                     for red, green, blue in colors),
            width=79, initial_indent="  ", subsequent_indent="  "))


def places_of_the_focus(directory):
    for path in sorted(directory.glob("focus-*.png")):
        with Image.open(path) as picture:
            image = picture.convert("RGB")
        green = Image.new("1", image.size)
        green.putdata([pixel == FOCUS for pixel in image.getdata()])
        print(f"{path.stem}: {green.getbbox() or 'nothing shows it'}")


def main():
    directory = pathlib.Path(sys.argv[1])
    report(directory)
    places_of_the_focus(directory)


if __name__ == "__main__":
    main()
