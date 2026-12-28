#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints parts of the pictures run.sh has taken, one letter for each pixel.

Usage: report.py <directory of the pictures>

OPEN LOOK draws with four grays and black, so that a letter says all there is:
see LETTERS. Needs Pillow.
"""

import pathlib
import sys

from PIL import Image

LETTERS = {
    "CCCCCC": ".",  # the surface
    "B7B7B7": "o",  # what is pressed or chosen
    "666666": "s",  # the shade
    "F4F4F4": "W",  # the light
    "000000": "#",
    "40A0C0": "~",  # the desktop, as olwm colors it
}

# name, picture, left, top, right, bottom
PARTS = (
    ("button", "active", 58, 82, 122, 106),
    ("button, pressed", "button", 58, 82, 122, 106),
    ("default button", "active", 148, 82, 220, 106),
    ("disabled button", "active", 238, 82, 312, 106),
    ("button with a menu", "active", 338, 82, 400, 106),
    ("check boxes, off and on", "active", 58, 124, 152, 150),
    ("check box, pressed", "check-off", 58, 124, 90, 150),
    ("choices, the first chosen", "active", 58, 160, 170, 192),
    ("stack", "active", 58, 204, 170, 230),
    ("text field", "active", 58, 240, 190, 266),
    ("number", "active", 58, 274, 212, 300),
    ("number, pressed", "number-up", 172, 274, 212, 300),
    ("slider", "active", 58, 312, 190, 342),
    ("slider, pressed", "slider", 100, 312, 140, 342),
    ("slider with end boxes", "active", 238, 312, 400, 342),
    ("gauge", "active", 58, 352, 190, 380),
    ("list", "active", 58, 392, 204, 530),
    ("scroll bar, away from the end", "scrolled", 180, 416, 208, 530),
    ("scroll bar, pressed", "elevator-down", 180, 416, 208, 530),
    ("focus of a text field", "focus-0", 58, 240, 190, 272),
    ("menu", "menu", 330, 82, 440, 220),
    ("item of a menu", "menu-item", 330, 110, 440, 146),
    ("submenu", "submenu", 330, 146, 520, 230),
    ("active window, upper left", "active", 38, 38, 110, 74),
    ("active window, title", "active", 330, 38, 420, 70),
    ("active window, lower right", "active", 670, 570, 712, 612),
    ("inactive window, upper left", "inactive", 38, 38, 110, 74),
    ("window with a pushpin", "popup", 358, 38, 410, 70),
    ("pushpin, pulled out", "pin", 358, 38, 410, 70),
)


def main():
    directory = pathlib.Path(sys.argv[1])
    print(" ".join(f"{letter}={color}" for color, letter in LETTERS.items()))
    pictures = {}
    for name, source, left, top, right, bottom in PARTS:
        if source not in pictures:
            with Image.open(directory / f"{source}.png") as image:
                pictures[source] = image.convert("RGB")
        image = pictures[source]
        print(f"{name} ({source}, from {left}, {top})")
        for y in range(top, bottom):
            print("  " + "".join(
                LETTERS.get("{:02X}{:02X}{:02X}".format(
                    *image.getpixel((x, y))), "?")
                for x in range(left, right)))


if __name__ == "__main__":
    main()
