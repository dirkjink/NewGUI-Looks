#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints the pixels of the pictures run.sh has taken, a letter for each color.

Usage: report.py <directory of the pictures>

The letters: . window, W white, s shadow, # black, c scroll bar, a disabled text,
N title bar, b labels, 1 2 3 the first tabs, ? another color. The pictures show 6
bits of a color, so that CC appears as CF; the colors as the system names them
come first. For every part its picture and its area, then a line for each row of
pixels. Needs Pillow.
"""

import pathlib
import sys

from PIL import Image

LETTERS = {
    (0xCF, 0xCF, 0xCF): ".",
    (0xFF, 0xFF, 0xFF): "W",
    (0x80, 0x80, 0x80): "s",
    (0x83, 0x83, 0x83): "s",
    (0x00, 0x00, 0x00): "#",
    (0xC0, 0xC0, 0xC0): "c",
    (0xA0, 0xA0, 0xA0): "a",
    (0x28, 0x00, 0xA8): "N",
    (0x00, 0x00, 0xA8): "b",
    (0x57, 0xD8, 0xFF): "1",
    (0x80, 0xD8, 0xA8): "2",
    (0x80, 0x90, 0xFF): "3",
}
# the part, its picture and its area
PARTS = [
    ("button, upper left", "controls", (27, 30, 38, 40)),
    ("button, lower right", "controls", (98, 48, 109, 58)),
    ("default button", "controls", (117, 30, 127, 40)),
    ("button, disabled", "controls", (207, 30, 221, 40)),
    ("button pressed, upper left", "press-button", (27, 30, 38, 40)),
    ("button pressed, lower right", "press-button", (98, 48, 109, 58)),
    ("button with the focus", "focus-button", (27, 30, 109, 58)),
    ("check box", "controls", (27, 72, 43, 89)),
    ("check box on", "controls", (117, 72, 133, 89)),
    ("check box between", "controls", (207, 72, 223, 89)),
    ("check box pressed", "press-check", (27, 72, 43, 89)),
    ("check box with the focus", "focus-check", (27, 72, 90, 89)),
    ("radio button", "controls", (296, 72, 313, 89)),
    ("radio button on", "controls", (386, 72, 404, 89)),
    ("radio button pressed", "press-radio", (296, 72, 313, 89)),
    ("field", "controls", (28, 130, 46, 156)),
    ("spinner", "controls", (440, 134, 469, 156)),
    ("spinner pressed", "press-spin-up", (440, 134, 469, 156)),
    ("drop-down", "controls", (106, 166, 129, 190)),
    ("drop-down pressed", "press-drop", (106, 166, 129, 190)),
    ("slider, left", "controls", (50, 211, 64, 233)),
    ("slider, thumb", "controls", (106, 211, 122, 234)),
    ("slider with the focus", "focus-slider", (106, 211, 122, 234)),
    ("slider, right", "controls", (196, 220, 206, 232)),
    ("slider, vertical", "controls", (530, 364, 546, 380)),
    ("progress bar, left", "controls", (254, 215, 264, 227)),
    ("progress bar, right", "controls", (452, 215, 462, 227)),
    ("wide scroll bar, upper end", "controls", (577, 30, 597, 54)),
    ("wide scroll bar, thumb", "controls", (577, 78, 597, 112)),
    ("wide scroll bar, disabled", "controls", (247, 270, 268, 289)),
    ("scroll bar, upper end", "frames", (280, 204, 298, 242)),
    ("scroll bar, left end", "frames", (22, 420, 64, 438)),
    ("scroll bar, lower end", "lists", (162, 120, 184, 152)),
    ("tabs", "controls", (226, 298, 406, 330)),
    ("page of the tabs", "controls", (478, 386, 490, 398)),
    ("group, upper left", "controls", (26, 300, 40, 316)),
    ("group, lower right", "controls", (198, 382, 210, 393)),
    ("sign of a closed row", "lists", (234, 54, 252, 72)),
    ("sign of an open row", "lists", (202, 36, 220, 54)),
    ("titles of columns", "lists", (466, 28, 480, 66)),
    ("frame, upper left", "frames", (19, 159, 60, 186)),
    ("frame, upper right", "frames", (236, 159, 301, 186)),
    ("frame, lower right", "frames", (290, 430, 301, 441)),
    ("frame without the focus", "frames", (19, 19, 50, 46)),
    ("frame of a dialog", "frames", (576, 159, 605, 186)),
    ("close pressed", "press-close", (243, 166, 260, 183)),
    ("minimize pressed", "press-min", (262, 166, 276, 183)),
    ("maximize pressed", "press-max", (280, 166, 296, 183)),
    ("menu, left", "menu-file", (22, 182, 46, 236)),
    ("menu, right", "menu-file", (146, 256, 168, 308)),
]


def main():
    directory = pathlib.Path(sys.argv[1])

    def picture(name):
        with Image.open(directory / f"{name}.png") as image:
            return image.convert("RGB")

    print((directory / "values.txt").read_text(encoding="ascii").strip())
    for part, name, (x0, y0, x1, y1) in PARTS:
        image = picture(name)
        print(f"{part}: {name} {x0},{y0}")
        for y in range(y0, y1):
            print("  " + "".join(LETTERS.get(image.getpixel((x, y)), "?")
                                 for x in range(x0, x1)))


if __name__ == "__main__":
    main()
