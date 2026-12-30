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
SIGNS = (".#" + string.ascii_letters + string.digits + "+*-=/%&@$!"
         + "".join(map(chr, itertools.chain(range(0x3B1, 0x3CA),
                                            range(0x430, 0x460)))))

# name, picture, left, top, width, height
PARTS = [
    ("window, left", "frames", 418, 118, 40, 25),
    ("window, right", "frames", 680, 118, 44, 25),
    ("window, below left", "frames", 418, 288, 40, 12),
    ("window, below right", "frames", 684, 288, 40, 12),
    ("window behind, left", "frames", 38, 118, 40, 25),
    ("window behind, right", "frames", 300, 118, 44, 25),
    ("window behind, below left", "frames", 38, 288, 40, 12),
    ("fixed window, below left", "frames-fixed", 418, 568, 40, 12),
    ("dialog, separator", "dialog", 400, 322, 8, 8),
    ("dialog, buttons", "dialog", 434, 488, 90, 28),
    ("button minimize, under the mouse", "hover-window-minimize", 680, 125, 12, 12),
    ("button minimize, pressed", "press-window-minimize", 680, 125, 12, 12),
    ("button zoom, under the mouse", "hover-window-zoom", 693, 125, 12, 12),
    ("button zoom, pressed", "press-window-zoom", 693, 125, 12, 12),
    ("button close, under the mouse", "hover-window-close", 706, 125, 12, 12),
    ("button close, pressed", "press-window-close", 706, 125, 12, 12),
    ("check box, on", "dialog", 322, 212, 12, 12),
    ("check box", "dialog", 322, 240, 12, 12),
    ("check box, under the mouse", "hover-check", 322, 240, 12, 12),
    ("check box, pressed", "press-check", 322, 240, 12, 12),
    ("radio button, on", "dialog", 609, 212, 12, 12),
    ("radio button", "dialog", 609, 226, 12, 12),
    ("radio button, under the mouse", "hover-radio", 609, 226, 12, 12),
    ("radio button, pressed", "press-radio", 609, 226, 12, 12),
    ("slider", "dialog", 532, 390, 78, 16),
    ("slider, pressed", "press-slider", 532, 390, 78, 16),
    ("upright slider", "dialog-area", 405, 268, 16, 40),
    ("button, under the mouse", "hover-button", 476, 488, 48, 28),
    ("button, pressed", "press-button", 476, 488, 48, 28),
    ("sunk area", "dialog-area", 418, 267, 8, 8),
    ("menu, left", "menu-4", 628, 268, 30, 100),
    ("menu, right", "menu-4", 750, 268, 26, 100),
    ("scroll bar", "icons", 500, 466, 70, 12),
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


def main():
    report(pathlib.Path(sys.argv[1]))


if __name__ == "__main__":
    main()
