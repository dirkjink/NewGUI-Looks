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
PARTS = (
    ("button, rest", "plain", 36, 36, 14, 26),
    ("button, hover", "hover-button", 36, 36, 14, 26),
    ("button, pressed", "press-button", 36, 36, 14, 26),
    ("check box, off", "plain", 36, 76, 26, 26),
    ("check box, pressed", "press-check", 36, 76, 26, 26),
    ("check box, on", "plain", 136, 76, 26, 26),
    ("radio button, on", "plain", 336, 76, 26, 26),
    ("text field", "plain", 36, 116, 14, 26),
    ("text field, pressed", "press-entry", 36, 116, 14, 26),
    ("text field, focus", "focus-entry", 74, 116, 14, 26),
    ("slider of libpanel", "plain", 36, 154, 50, 30),
    ("group", "plain", 36, 196, 14, 14),
    ("list with its scroll bar", "plain", 216, 236, 24, 24),
    ("button of libcontrol", "plain", 36, 396, 14, 26),
    ("button of libcontrol, on", "plain", 136, 396, 14, 26),
    ("button with a picture, off and on", "plain", 236, 396, 66, 26),
    ("slider of libcontrol", "plain", 90, 476, 40, 20),
    ("slider of libcontrol, upright", "plain", 216, 476, 20, 54),
    ("list of libcontrol, chosen row", "plain", 256, 492, 24, 22),
    ("tabs", "plain", 36, 598, 130, 26),
    ("window with the focus, scroll bar", "focus-lines", 440, 500, 28, 20),
    ("window without the focus", "plain", 440, 500, 28, 20),
    ("window, chosen text", "chosen-text", 460, 392, 24, 20),
    ("menu", "menu-window", 568, 648, 14, 24),
    ("menu, chosen item", "menu-window-item", 568, 684, 14, 24),
    ("Acme, its tags", "plain", 444, 14, 24, 60),
    ("Acme, a tag with chosen text", "acme-chosen-tag", 536, 14, 30, 24),
    ("Acme, scroll bar and page", "plain", 444, 96, 24, 24),
    ("Acme, chosen text", "acme-chosen", 460, 100, 24, 24),
    ("Acme, between two columns", "plain", 778, 34, 30, 30),
)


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
    for scheme in ("light", "dark"):
        report(pathlib.Path(sys.argv[1]) / scheme)


if __name__ == "__main__":
    main()
