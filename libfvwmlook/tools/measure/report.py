#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints the colors along lines through the pictures run.sh has taken.

Usage: report.py <directory of the pictures>

For every picture: H from left to right along a row, V from top to bottom along a
column, counted from the frame's left upper corner, from 3 pixels outside the
frame on. An entry "2:FFFFFF" means: from 2 pixels after the corner on, this
color. Last, the surface, the light and the dark line of frames in other colors.
Needs Pillow.
"""

import pathlib
import sys

from PIL import Image

OUTSIDE = 3
# the frame around a content of 300 x 200
WIDTH = 314
HEIGHT = 233
ROWS = (0, 1, 2, 3, 5, 6, 7, 8, 9, 12, 16, 18, 24, 25, 26, 30, 100, 206, 207, 208,
        209, 227, 230, 232)
COLUMNS = (0, 1, 3, 6, 7, 8, 12, 24, 25, 26, 27, 60, 270, 276, 288, 290, 298, 306,
           310)
PICTURES = {  # name: the corner of the frame
    "active": (60, 60),
    "inactive": (60, 60),
    "dialog": (480, 380),
    "border-pressed": (60, 60),
    "title-pressed": (60, 60),
    "minimize-pressed": (60, 60),
    "maximize-pressed": (60, 380),
}


def runs(image, points):
    result, last = [], None
    for at, point in points:
        color = "{:02X}{:02X}{:02X}".format(*image.getpixel(point)[:3])
        if color != last:
            result.append(f"{at}:{color}")
            last = color
    return " ".join(result)


def main():
    directory = pathlib.Path(sys.argv[1])
    for name, (x, y) in PICTURES.items():
        print(name)
        with Image.open(directory / f"{name}.ppm") as image:
            for row in ROWS:
                print(f"  H{row}", runs(image, [
                    (at, (x + at, y + row))
                    for at in range(-OUTSIDE, WIDTH + OUTSIDE)]))
            for column in COLUMNS:
                print(f"  V{column}", runs(image, [
                    (at, (x + column, y + at))
                    for at in range(-OUTSIDE, HEIGHT + OUTSIDE)]))
    # surface, light and dark of other colors
    for path in sorted(directory.glob("color-*.ppm")):
        with Image.open(path) as image:
            print(path.stem, *("{:02X}{:02X}{:02X}".format(
                *image.getpixel((160, 60 + y))[:3]) for y in (3, 1, 5)))


if __name__ == "__main__":
    main()
