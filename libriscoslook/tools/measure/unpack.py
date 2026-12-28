#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Unpacks a part of an archive that was packed on RISC OS.

Usage: unpack.py <archive> <directory in it> <directory to unpack to>

RISC OS keeps the type of a file beside its name. The archive has it in a field
of its own, and RPCEmu expects it at the end of the name, as in "!Run,feb".
"""

import pathlib
import struct
import sys
import zipfile

ACORN = 0x4341  # the ID of the field


def suffix_of(extra):
    while len(extra) >= 4:
        kind, length = struct.unpack("<HH", extra[:4])
        field, extra = extra[4:4 + length], extra[4 + length:]
        if kind == ACORN and field[:4] == b"ARC0":
            load, execute = struct.unpack("<II", field[4:12])
            if load >> 20 == 0xFFF:
                return f",{(load >> 8) & 0xFFF:03x}"
            return f",{load:x}-{execute:x}"
    return ""


def main():
    archive, start, target = sys.argv[1:]
    root = pathlib.Path(target).resolve()
    root.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(archive) as opened:
        for member in opened.infolist():
            name = member.filename.removeprefix(start)
            if not member.filename.startswith(start) or not name:
                continue
            path = (root / (name + ("" if member.is_dir()
                                    else suffix_of(member.extra)))).resolve()
            if root not in path.parents:
                raise ValueError(f"{member.filename} leaves the directory")
            if member.is_dir():
                path.mkdir(parents=True, exist_ok=True)
            else:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(opened.read(member))


if __name__ == "__main__":
    main()
