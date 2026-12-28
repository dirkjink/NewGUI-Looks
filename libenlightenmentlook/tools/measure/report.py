#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints the colors along lines through the pictures run.sh has taken.

Usage: report.py <directory of the pictures>

For every control and state: H from left to right through the middle, V from top
to bottom, both from 8 pixels outside the control on; for the window: H through
the title bar and through the shadow beside it, V through its middle, from 40
pixels outside. An entry "2:F0F0F0" means: from 2 pixels after the edge on, this
color. Needs Pillow.
"""

import pathlib
import sys

from PIL import Image

OUTSIDE = 8
# the window's content in desktop.sh and the height of its title bar
WINDOW = (400, 300, 420, 260)
TITLE_BAR = 23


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


def lines(name, image, box, row, column, outside=OUTSIDE):
    x, y, width, height = box
    print(name, width, height)
    print("  H", runs(image, [(at, (x + at, y + row))
                              for at in range(-outside, width + outside)]))
    print("  V", runs(image, [(at, (x + column, y + at))
                              for at in range(-outside, height + outside)]))


def controls(directory, palette):
    for line in (directory / f"{palette}.txt").read_text("utf-8").splitlines():
        name, *numbers = line.split()
        box = tuple(map(int, numbers))
        for state in ("rest", "hover", "pressed"):
            kind = "all" if state == "rest" else name
            path = directory / f"{palette}-{kind}-{state}.ppm"
            if path.exists():
                lines(f"{palette} {name} {state}", Image.open(path), box,
                      box[3] // 2, 8)


def desktop(directory, palette):
    x, y, width, height = WINDOW
    whole = (x, y - TITLE_BAR, width, height + TITLE_BAR)
    for path in sorted(directory.glob(f"frame-{palette}-*.png")):
        image = Image.open(path).convert("RGB")
        lines(path.stem, image, whole, 12, 100, 40)
    # the controls of window.c: the button, the field, the bar of the list
    for name, box in (("focus-{}-4", (440, 330, 120, 27)),
                      ("focus-{}-1", (440, 380, 120, 27)),
                      ("focus-{}-tool-tip", (565, 300, 100, 60)),
                      ("scroll-{}-rest", (705, 320, 15, 220)),
                      ("scroll-{}-hover", (705, 320, 15, 220)),
                      ("scroll-{}-pressed", (705, 320, 15, 220))):
        name = name.format(palette)
        image = Image.open(directory / f"{name}.png").convert("RGB")
        lines(name, image, box, 14, 14)


def main():
    directory = pathlib.Path(sys.argv[1])
    for palette in ("light", "default"):
        controls(directory, palette)
        desktop(directory, palette)


if __name__ == "__main__":
    main()
