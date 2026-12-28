#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints the colors along lines through the pictures run.sh has taken.

Usage: report.py <directory of the pictures>

For every control and state: H from left to right through the middle, V from top
to bottom, near the left edge, where no text is, both from 3 pixels outside the
control on; for the window: H through the title bar and through the content, V
through the title bar's middle and through the first button. An entry
"2:C6B2A8" means: from 2 pixels after the edge on, this color. Needs Pillow.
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
    for what in ("controls", "menu"):
        for line in (directory / f"{what}.txt").read_text("utf-8").splitlines():
            name, *numbers = line.split()
            box = tuple(map(int, numbers))
            states = [(directory / f"{what}.png", "rest")]
            states += [(directory / f"{name}-{state}.png", state)
                       for state in ("hover", "pressed", "focus")]
            if name.startswith("item"):
                continue
            for path, state in states:
                if path.exists():
                    lines(f"{name} {state}", Image.open(path).convert("RGB"),
                          box, [box[3] // 2], [min(6, box[2] // 2)])
    # the menu opens below its title, where desktop.sh measured it
    with Image.open(directory / "menu-item.png") as image:
        lines("menu open", image.convert("RGB"), (14, 40, 135, 109),
              [12, 65, 92], [4, 9])
    # the window's content is 300 x 200 at 107, 123
    for state in ("active", "inactive", "minimize", "maximize", "menu"):
        with Image.open(directory / f"frame-{state}.png") as image:
            lines(f"window {state}", image.convert("RGB"), (100, 100, 314, 230),
                  [3, 15, 100], [10, 20, 60, 270, 290])


if __name__ == "__main__":
    main()
