#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints parts of the pictures run.sh has taken, a number for each pixel.

Usage: report.py <directory of the pictures>

A gray is two hexadecimal digits, another color six. An "across" or "down" is
one row or column, in which "x4" stands for four pixels of the color before it;
the others are areas, a line for each row of pixels. Needs Pillow.
"""

import itertools
import pathlib
import sys

from PIL import Image

# name, picture, kind, left, top, right, bottom
PARTS = (
    ("button", "controls", "down", 290, 53, 291, 78),
    ("button", "controls", "across", 280, 58, 388, 59),
    ("button, pressed", "button", "down", 290, 53, 291, 78),
    ("button, disabled", "disabled", "area", 283, 54, 299, 77),
    ("check box, off", "controls", "area", 393, 54, 415, 77),
    ("check box, on", "disabled", "area", 393, 54, 415, 77),
    ("radio, on and off", "controls", "area", 283, 105, 303, 145),
    ("drop-down", "controls", "area", 362, 185, 385, 207),
    ("drop-down, pressed", "popup", "down", 290, 185, 291, 207),
    ("value", "controls", "down", 460, 84, 461, 118),
    ("field", "controls", "area", 494, 226, 502, 248),
    ("field, focus", "values", "across", 494, 237, 595, 238),
    ("frame of two edges", "controls", "across", 82, 300, 166, 301),
    ("slider", "controls", "area", 453, 175, 492, 197),
    ("arrows", "controls", "area", 453, 284, 475, 308),
    ("arrow, pressed", "arrow", "area", 453, 284, 475, 308),
    ("list, selected row", "files", "down", 440, 54, 441, 80),
    ("title bar", "controls", "down", 200, 35, 201, 53),
    ("title bar without the focus", "behind", "down", 215, 137, 216, 155),
    ("frame", "controls", "across", 73, 250, 84, 251),
    ("frame", "controls", "across", 704, 330, 715, 331),
    ("frame", "controls", "down", 200, 340, 201, 349),
    ("button that closes", "window", "area", 174, 138, 192, 154),
    ("button that closes, pressed", "close", "area", 174, 138, 192, 154),
    ("buttons at the right", "window", "area", 244, 138, 276, 154),
    ("button that maximizes, pressed", "zoom", "area", 244, 138, 276, 154),
    ("button for the depth, pressed", "depth", "area", 244, 138, 276, 154),
    ("button that resizes", "files", "area", 568, 524, 591, 541),
    ("titles of menus", "title", "down", 172, 35, 173, 53),
    ("menu", "item", "down", 170, 50, 171, 125),
    ("item of a menu", "item", "across", 73, 100, 183, 101),
    ("submenu", "item", "area", 166, 87, 182, 101),
)


def text_of(pixel):
    red, green, blue = pixel
    if red == green == blue:
        return f"{red:02X}"
    return f"{red:02X}{green:02X}{blue:02X}"


def line_of(pixels):
    parts = []
    for text, same in itertools.groupby(map(text_of, pixels)):
        count = len(list(same))
        parts.append(text if count == 1 else f"{text}x{count}")
    return " ".join(parts)


def main():
    directory = pathlib.Path(sys.argv[1])
    pictures = {}
    for name, source, kind, left, top, right, bottom in PARTS:
        if source not in pictures:
            with Image.open(directory / f"{source}.png") as image:
                pictures[source] = image.convert("RGB")
        image = pictures[source]
        print(f"{name} ({source}, {kind}, from {left}, {top})")
        rows = [[image.getpixel((x, y)) for x in range(left, right)]
                for y in range(top, bottom)]
        if kind == "area":
            for row in rows:
                print("  " + " ".join(map(text_of, row)))
        else:
            pixels = [pixel for row in rows for pixel in row]
            print(f"  {line_of(pixels)}")


if __name__ == "__main__":
    main()
