#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints the colors along lines through the pictures run.sh has taken.

Usage: report.py <directory of the pictures>

For every control and state: H from left to right through the middle and along
the first row, V from top to bottom near the left edge and through the middle,
all from 4 pixels outside the control on, whose size is that without its border;
for twm: H and V through the title, the content and the menu. An entry
"2:FFFFFF" means: from 2 pixels after the edge on, this color;
"2:FFFFFF/000000": from there on, these two take turns. Needs Pillow.
"""

import pathlib
import sys

from PIL import Image

OUTSIDE = 4
# so many pixels in turns make a pattern
PATTERN = 4


def runs(image, points):
    pixels = [(at, "{:02X}{:02X}{:02X}".format(*image.getpixel(point)[:3]))
              for at, point in points
              if 0 <= point[0] < image.width and 0 <= point[1] < image.height]
    result, i = [], 0
    while i < len(pixels):
        at, color = pixels[i]
        end = i + 1
        while end < len(pixels) and pixels[end][1] == color:
            end += 1
        if end == i + 1 and end < len(pixels):
            pair = (color, pixels[end][1])
            turns = i
            while turns < len(pixels) and pixels[turns][1] == pair[(turns - i) % 2]:
                turns += 1
            if turns - i >= PATTERN:
                result.append(f"{at}:{pair[0]}/{pair[1]}")
                i = turns
                continue
        result.append(f"{at}:{color}")
        i = end
    return " ".join(result)


def lines(name, image, box, rows, columns):
    x, y, width, height = box
    print(name, width, height)
    for row in rows:
        print(f"  H{row}", runs(image, [
            (at, (x + at, y + row))
            for at in range(-OUTSIDE, width + OUTSIDE)]))
    for column in columns:
        print(f"  V{column}", runs(image, [
            (at, (x + column, y + at))
            for at in range(-OUTSIDE, height + OUTSIDE)]))


def picture(path):
    with Image.open(path) as image:
        return image.convert("RGB")


def main():
    directory = pathlib.Path(sys.argv[1])
    for what in ("controls", "menu"):
        for line in (directory / f"{what}.txt").read_text("utf-8").splitlines():
            name, *numbers = line.split()
            box = tuple(map(int, numbers))
            states = [(directory / f"{what}.png", "rest")]
            states += [(directory / f"{name}-{state}.png", state)
                       for state in ("hover", "pressed", "focus")]
            for path, state in states:
                if path.exists():
                    lines(f"{name} {state}", picture(path), box,
                          [0, box[3] // 2], [1, box[2] // 2])
    for line in (directory / "reverse.txt").read_text("utf-8").splitlines():
        name, *numbers = line.split()
        box = tuple(map(int, numbers))
        lines(f"{name} reverse", picture(directory / "reverse.png"), box,
              [box[3] // 2], [box[2] // 2])
    # the tool tip, and the menu below its title, where desktop.sh shows them
    lines("tip", picture(directory / "tip.png"), (0, 32, 60, 20), [2, 10], [3])
    lines("menu open", picture(directory / "menu-item.png"), (12, 30, 66, 68),
          [2, 14, 30, 50], [2, 40])
    # the window's content is 300 x 200 at 102, 123
    for state in ("active", "inactive"):
        lines(f"window {state}", picture(directory / f"frame-{state}.png"),
              (100, 100, 304, 225), [0, 2, 5, 11, 100],
              [10, 11, 15, 100, 290, 296])
    lines("menu of twm", picture(directory / "frame-menu.png"),
          (423, 51, 158, 131), [30, 45], [4, 100])


if __name__ == "__main__":
    main()
