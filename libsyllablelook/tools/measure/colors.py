#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Gives every color of Syllable's settings a value of its own.

Usage: colors.py <file of the settings of the application server>

What is drawn in one of them shows then which one it is.
"""

import pathlib
import re
import sys

COLORS = ("504030", "F0E0D0", "203040", "C02020", "20C020", "F0F010", "10F0F0",
          "706050", "8020A0", "305070", "B09070", "907050", "FF80FF", "80FF80",
          "4060FF", "A0FFFF", "FF8000")


def main():
    settings = pathlib.Path(sys.argv[1])
    text = settings.read_text()
    for i, color in enumerate(COLORS):
        red, green, blue = bytes.fromhex(color)
        text, count = re.subn(
            f"Color {i:02} = .*",
            f"Color {i:02} = {red:03} {green:03} {blue:03} 255", text)
        if count != 1:
            raise SystemExit(f"no color {i} in {settings}")
    settings.write_text(text)


if __name__ == "__main__":
    main()
