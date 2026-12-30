#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Prints parts of the pictures run.sh has taken, a character for each pixel.

Usage: report.py <directory of the pictures>

Below each part stand the colors its characters mean, in the order in which they
appear. "x4" after a row stands for four rows like it. Needs Pillow.
"""

import itertools
import pathlib
import string
import sys

from PIL import Image, ImageChops

# The most colors a part has; the others are "?"
SIGNS = (".#" + string.ascii_letters + string.digits + "+*-=/%&@$!"
         + "".join(map(chr, itertools.chain(range(0x3B1, 0x3CA),
                                            range(0x430, 0x460)))))

# name, picture, left, top, width, height
PARTS = [
    *((f"window, {side} ({variant})", f"{variant}/frames", left, top, width,
       height)
      for variant in ("default", "dark")
      for side, left, top, width, height in (
          ("left", 40, 340, 30, 28),
          ("right", 291, 340, 61, 28),
          ("below left", 40, 512, 14, 10),
          ("below right", 338, 512, 14, 10))),
    *((f"window without the focus, {side}", "default/frames", left, top, width,
       height)
      for side, left, top, width, height in (("left", 40, 40, 30, 28),
                                             ("right", 291, 40, 61, 28),
                                             ("below left", 40, 212, 14, 10))),
    ("long title, right", "default/frames-long", 270, 340, 40, 28),
    ("window that cannot be resized, right", "default/fixed", 291, 340, 61, 28),
    ("maximized window, right", "default/maximized", 1150, 0, 50, 28),
    ("dialog, right", "default/dialog", 560, 40, 52, 28),
]

# picture, left, top: the round buttons, 15 x 17, with their colors
BUTTONS = [("button of the menu", 49, 349), ("button minimize", 294, 349),
           ("button maximize", 311, 349), ("button close", 328, 349),
           ("button close, without the focus", 328, 49)]

# compared with the picture without the mouse
STATES = [f"{state}-{name}" for state in ("hover", "press")
          for name in ("menu", "minimize", "maximize", "close", "other-close")
          if (state, name) not in (("press", "menu"), ("press", "other-close"))]


def report(directory):
    for name, source, left, top, width, height in PARTS:
        with Image.open(directory / f"{source}.png") as picture:
            image = picture.convert("RGB")
        print(f"{name} ({source}, from {left}, {top})")
        colors = {}

        def sign_of(color, colors=colors):
            if color not in colors:
                place = len(colors)
                colors[color] = SIGNS[place] if place < len(SIGNS) else "?"
            return colors[color]

        rows = ["".join(sign_of(image.getpixel((x, y)))
                        for x in range(left, left + width))
                for y in range(top, top + height)]
        for row, same in itertools.groupby(rows):
            count = len(list(same))
            print(f"  {row}" + (f" x{count}" if count > 1 else ""))
        print("  " + " ".join(f"{sign}={red:02X}{green:02X}{blue:02X}"
                              for (red, green, blue), sign in colors.items()
                              if sign != "?"))


def report_buttons(directory):
    with Image.open(directory / "default/frames.png") as picture:
        image = picture.convert("RGB")
    for name, left, top in BUTTONS:
        print(f"{name} (default/frames, from {left}, {top})")
        for y in range(top, top + 17):
            print("  " + " ".join(
                "%02X%02X%02X" % image.getpixel((x, y))
                for x in range(left, left + 15)))
    for variant in ("default", "green", "dark"):
        with Image.open(directory / variant / "frames.png") as picture:
            still = picture.convert("RGB")
        if variant == "green":
            changed = ImageChops.difference(image, still).getbbox()
            print(f"another accent changes: {changed or 'nothing'}")
        for state in STATES:
            with Image.open(directory / variant / f"{state}.png") as picture:
                changed = ImageChops.difference(still,
                                                picture.convert("RGB"))
            print(f"{variant}, {state} changes: "
                  f"{changed.getbbox() or 'nothing'}")


def main():
    directory = pathlib.Path(sys.argv[1])
    report(directory)
    report_buttons(directory)


if __name__ == "__main__":
    main()
