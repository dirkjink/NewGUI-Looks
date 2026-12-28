#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints the pixels of the pictures run.sh has taken, a letter for each color.

Usage: report.py <directory of the pictures>

The letters: . window, W white, s shadow, d dark shadow, # black, N navy,
? another color. For every part its picture and its area, then a line for each
row of pixels; for title bars the colors along them. Needs Pillow.
"""

import pathlib
import sys

from PIL import Image

LETTERS = {
    (0xD4, 0xD0, 0xC8): ".",
    (0xFF, 0xFF, 0xFF): "W",
    (0x80, 0x80, 0x80): "s",
    (0x40, 0x40, 0x40): "d",
    (0x00, 0x00, 0x00): "#",
    (0x0A, 0x24, 0x6A): "N",
}
# the part, its picture and its area
PARTS = [
    ("button, upper left", "controls", (18, 18, 34, 30)),
    ("button, lower right", "controls", (82, 33, 98, 45)),
    ("button pressed", "button-pressed", (18, 18, 34, 30)),
    ("button with the focus", "button-focus", (18, 18, 34, 30)),
    ("default button", "controls", (108, 18, 124, 30)),
    ("button that is on", "controls", (378, 18, 394, 30)),
    ("check box", "controls", (18, 58, 36, 76)),
    ("check box on", "controls", (108, 58, 126, 76)),
    ("check box between", "controls", (198, 58, 216, 76)),
    ("check box on, disabled", "controls", (108, 82, 126, 100)),
    ("radio button", "controls", (288, 58, 306, 76)),
    ("radio button on", "controls", (378, 58, 396, 76)),
    ("radio button pressed", "radio-pressed", (288, 58, 306, 76)),
    ("field, left", "controls", (18, 118, 26, 143)),
    ("field, right", "controls", (112, 118, 124, 143)),
    ("spinner", "controls", (404, 118, 432, 143)),
    ("spinner pressed", "spinner-pressed", (404, 118, 432, 143)),
    ("drop-down", "controls", (94, 158, 124, 184)),
    ("drop-down pressed", "drop-down-pressed", (94, 158, 124, 184)),
    ("slider", "controls", (94, 200, 112, 232)),
    ("slider pressed", "slider-pressed", (94, 200, 112, 232)),
    ("progress bar", "controls", (18, 243, 46, 263)),
    ("scroll bar, left", "controls", (18, 278, 40, 298)),
    ("scroll bar, pressed", "scroll-arrow-pressed", (18, 278, 40, 298)),
    ("scroll bar, disabled", "controls", (238, 278, 260, 298)),
    ("scroll bar, thumb", "controls", (66, 278, 124, 298)),
    ("scroll bar, upper end", "controls", (518, 18, 538, 44)),
    ("scroll bar, lower end", "controls", (518, 200, 538, 222)),
    ("tabs, first", "controls", (238, 348, 262, 374)),
    ("tabs, selected", "controls", (290, 348, 306, 374)),
    ("tabs, after it", "controls", (344, 348, 360, 374)),
    ("tabs, last", "controls", (396, 348, 412, 374)),
    ("page of the tabs", "controls", (490, 430, 504, 444)),
    ("group", "controls", (208, 312, 224, 382)),
    ("line", "controls", (238, 318, 248, 324)),
    ("sign of a tree", "lists", (195, 24, 210, 86)),
    ("title of a column", "lists", (358, 18, 372, 42)),
    ("between two titles", "lists", (434, 18, 448, 42)),
    ("title pressed", "column-pressed", (358, 18, 372, 42)),
    ("selected row", "list-focus", (18, 44, 26, 64)),
    ("frame, upper left", "frames", (338, 258, 352, 286)),
    ("frame, upper right", "frames", (580, 258, 644, 286)),
    ("frame, lower right", "frames", (632, 450, 644, 464)),
    ("minimize pressed", "minimize-pressed", (580, 258, 604, 286)),
    ("frame of a fixed size", "frames", (338, 18, 352, 46)),
    ("floating window", "frames", (836, 18, 864, 42)),
    ("title of a menu, open", "menu-item", (338, 280, 386, 304)),
    ("menu, left", "menu-item", (342, 300, 362, 404)),
    ("menu, right", "menu-item", (450, 300, 470, 404)),
]
# title bars: the picture, the row, and from where to where
BARS = [("active", "frames", 265, (344, 636)),
        ("inactive", "frames", 25, (24, 316))]


def main():
    directory = pathlib.Path(sys.argv[1])

    def picture(name):
        with Image.open(directory / f"{name}.png") as image:
            return image.convert("RGB")

    for part, name, (x0, y0, x1, y1) in PARTS:
        image = picture(name)
        print(f"{part}: {name} {x0},{y0}")
        for y in range(y0, y1):
            print("  " + "".join(LETTERS.get(image.getpixel((x, y)), "?")
                                 for x in range(x0, x1)))
    for part, name, y, (x0, x1) in BARS:
        image = picture(name)
        print(f"title bar, {part}: every 24 pixels")
        print("  " + " ".join("{:02X}{:02X}{:02X}".format(*image.getpixel((x, y)))
                              for x in range(x0, x1, 24)))


if __name__ == "__main__":
    main()
