#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints parts of the pictures run.sh has taken, a number for each pixel.

Usage: report.py <directory of the pictures>

A gray is two hexadecimal digits, another color six. An "across" or "down" is
one row or column, in which "x4" stands for four pixels of the color before it;
a "mean" is that of an area, for the surfaces with a grain; the others are areas,
a line for each row of pixels. Needs Pillow.
"""

import itertools
import pathlib
import sys

from PIL import Image

# name, picture, kind, left, top, right, bottom
PARTS = (
    ("button", "controls", "down", 70, 34, 71, 63),
    ("button", "controls", "across", 58, 38, 138, 39),
    ("button, pressed", "button", "down", 70, 34, 71, 63),
    ("default button", "controls", "down", 155, 30, 156, 66),
    ("default button, pressed", "default", "down", 155, 30, 156, 66),
    ("disabled button", "controls", "down", 250, 34, 251, 63),
    ("option, off", "controls", "area", 60, 74, 82, 96),
    ("option, on", "controls", "area", 145, 74, 167, 96),
    ("radio, off", "controls", "area", 337, 75, 357, 95),
    ("radio, on", "controls", "area", 416, 75, 436, 95),
    ("field", "controls", "down", 130, 104, 131, 132),
    ("field, focus", "field", "area", 48, 108, 60, 128),
    ("disabled field", "controls", "down", 250, 104, 251, 132),
    ("value", "controls", "down", 345, 104, 346, 132),
    ("button for a menu", "controls", "area", 355, 107, 377, 130),
    ("button for a menu, pressed", "popup", "area", 355, 107, 377, 130),
    ("arrows", "controls", "area", 431, 110, 464, 126),
    ("group", "controls", "across", 60, 180, 212, 181),
    ("group", "controls", "down", 180, 145, 181, 222),
    ("raised", "controls", "down", 250, 145, 251, 222),
    ("sunken", "controls", "down", 340, 145, 341, 222),
    ("disabled label", "controls", "area", 224, 238, 240, 251),
    ("selected", "controls", "down", 390, 232, 391, 258),
    ("menu", "menu", "down", 600, 28, 601, 175),
    ("item of a menu", "item", "across", 588, 90, 676, 91),
    ("tick", "item", "area", 589, 72, 603, 94),
    ("triangle", "menu", "area", 662, 132, 676, 146),
    ("line in a menu", "menu", "across", 588, 121, 676, 122),
    ("title bar", "controls", "down", 120, 0, 121, 22),
    ("title bar", "controls", "mean", 220, 4, 290, 15),
    ("title bar, focus", "setup", "down", 260, 38, 261, 60),
    ("title bar, focus", "setup", "mean", 220, 42, 370, 55),
    ("buttons at the left", "controls", "area", 49, 0, 91, 21),
    ("buttons at the right", "frames", "area", 540, 0, 581, 21),
    ("button that resizes", "controls", "area", 560, 521, 581, 542),
    ("button of a scroll bar", "controls", "area", 560, 20, 581, 41),
    ("button of a scroll bar, pressed", "arrow", "area", 560, 20, 581, 41),
    ("scroll bar, thumb", "controls", "across", 560, 200, 581, 201),
    ("scroll bar, thumb", "controls", "mean", 566, 60, 572, 300),
    ("scroll bar, grooves", "controls", "across", 560, 400, 581, 401),
    ("window", "controls", "mean", 300, 300, 500, 480),
    ("slider", "setup", "down", 380, 92, 381, 113),
    ("slider", "setup", "across", 372, 102, 552, 103),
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
        pixels = [pixel for row in rows for pixel in row]
        if kind == "mean":
            mean = tuple(round(sum(channel) / len(pixels))
                         for channel in zip(*pixels))
            print(f"  {text_of(mean)}")
        elif kind == "area":
            for row in rows:
                print("  " + " ".join(map(text_of, row)))
        else:
            print(f"  {line_of(pixels)}")


if __name__ == "__main__":
    main()
