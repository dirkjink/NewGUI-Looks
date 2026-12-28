#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints the colors along lines through the pictures run.sh has taken.

Usage: report.py <directory of the pictures>

For every control: H from left to right through the middle, V from top to
bottom, near the left edge, where no text is, both from 3 pixels outside the
control on; the same for the menu and the window. An entry "2:AAAAAA" means:
from 2 pixels after the edge on, this color. Needs Pillow.
"""

import pathlib
import sys

from PIL import Image

OUTSIDE = 3


def runs(image, points):
    result, last = [], None
    for at, point in points:
        if not (0 <= point[0] < image.width and 0 <= point[1] < image.height):
            continue
        color = "{:02X}{:02X}{:02X}".format(*image.getpixel(point)[:3])
        if color != last:
            result.append(f"{at}:{color}")
            last = color
    return " ".join(result)


def lines(name, image, box, rows, columns):
    x, y, width, height = box
    print(name, width, height)
    for row in rows:
        print(f"  H{row}", runs(image, [
            (at, (x + at, y + row)) for at in range(-OUTSIDE, width + OUTSIDE)]))
    for column in columns:
        print(f"  V{column}", runs(image, [
            (at, (x + column, y + at))
            for at in range(-OUTSIDE, height + OUTSIDE)]))


def main():
    directory = pathlib.Path(sys.argv[1])
    with Image.open(directory / "controls.png") as picture:
        image = picture.convert("RGB")
    for line in (directory / "controls.txt").read_text("utf-8").splitlines():
        name, *numbers = line.split()
        if name in ("size", "color"):
            print(line)
            continue
        box = tuple(map(int, numbers))
        lines(name, image, box, [box[3] // 2], [min(6, box[2] // 2)])
    # the menu opens in the upper left corner
    for state in ("menu", "menu-item"):
        with Image.open(directory / f"{state}.png") as picture:
            lines(state, picture.convert("RGB"), (0, 0, 80, 127),
                  [10, 52], [3, 70])
    # the window's content is 300 x 200 at 100, 200
    for state in ("", "-inactive", "-minimize", "-close"):
        with Image.open(directory / f"frame{state}.png") as picture:
            lines(f"window{state}", picture.convert("RGB"),
                  (99, 173, 302, 236), [13, 100, 231], [10, 60, 290])


if __name__ == "__main__":
    main()
