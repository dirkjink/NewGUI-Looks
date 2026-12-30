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
    ("window, left", "plain", 420, 40, 26, 28),
    ("window, right", "plain", 680, 40, 48, 28),
    ("window, below left", "plain", 420, 208, 10, 10),
    ("window, below right", "plain", 718, 208, 10, 10),
    ("window behind, left", "plain", 40, 40, 26, 28),
    ("window behind, right", "plain", 300, 40, 48, 28),
    ("window behind, below", "plain", 338, 208, 10, 10),
    ("window button close, hover", "hover-window-close", 704, 44, 20, 20),
    ("window button close, pressed", "press-window-close", 704, 44, 20, 20),
    ("window button zoom, hover", "hover-window-zoom", 684, 44, 20, 20),
    ("window button zoom, pressed", "press-window-zoom", 684, 44, 20, 20),
    ("window button minimize, hover", "hover-window-minimize", 664, 44, 20, 20),
    ("window button minimize, pressed", "press-window-minimize", 664, 44, 20, 20),
    ("dialog, left", "dialog", 320, 282, 24, 26),
    ("dialog, right", "dialog", 660, 282, 20, 26),
    ("dialog, below", "dialog", 660, 400, 20, 20),
    ("button, rest", "hover-button", 404, 377, 86, 28),
    ("button, focus", "hover-button", 511, 377, 86, 28),
    ("button, pressed", "press-button", 404, 377, 86, 28),
    ("button, on", "input", 54, 675, 33, 25),
    ("input", "input", 70, 648, 20, 28),
    ("tool tip", "tooltip", 0, 650, 20, 26),
    ("menu, item", "menu-item", 421, 60, 34, 44),
    ("menu, separator", "menu-item", 421, 232, 20, 10),
    ("menu, submenu", "menu-item", 640, 276, 22, 32),
    ("menu, below", "menu-item", 648, 415, 16, 8),
    ("menu, chosen", "menu-layer", 421, 276, 20, 30),
    ("menu, chosen, right", "menu-layer", 640, 276, 34, 30),
    ("menu, mark", "menu-layer2", 655, 360, 40, 26),
    ("list, chosen row", "list-row", 488, 408, 60, 26),
    ("bar, above", "list-row", 978, 133, 20, 24),
    ("bar, thumb", "list-row", 978, 234, 20, 24),
    ("bar, thumb below", "list-row", 978, 336, 20, 10),
    ("bar, below", "list-row", 978, 450, 20, 20),
    ("bar, thumb hover", "hover-bar", 978, 234, 20, 24),
    ("bar, thumb pressed", "press-bar", 978, 234, 20, 24),
    ("bar, button pressed", "press-bar-button", 978, 450, 20, 20),
    ("across, left", "list-row", 494, 467, 30, 18),
    ("across, thumb", "list-row", 680, 467, 30, 18),
    ("across, right", "list-row", 862, 467, 20, 18),
    ("across, button", "list-row", 960, 467, 24, 18),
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
