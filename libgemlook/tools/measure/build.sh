#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Makes a program for the Atari ST. The compiler is the one for Linux: the
# program calls no library and finds everything relative to where it runs, so
# that the system can load it as it is.
# Usage: build.sh <source> <program>
set -euo pipefail

work=$(mktemp -d)
trap 'rm -r "$work"' EXIT

cat > "$work/start.s" << 'END'
.section .first, "ax"
lea stack_end(%pc), %sp
bra.w run
.section .bss
.space 8192
stack_end: .long 0
END
cat > "$work/flat.ld" << 'END'
SECTIONS {
  . = 0;
  .text : {
    *(.first) *(.text*) *(.rodata*) *(.data*) *(.bss*) *(COMMON)
    . = ALIGN(4);
  }
  /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) }
}
END
m68k-linux-gnu-gcc -m68000 -mpcrel -Os -ffreestanding -fno-builtin \
  -fno-stack-protector -fno-common -Wall -Werror -c "$1" -o "$work/program.o"
m68k-linux-gnu-as -m68000 "$work/start.s" -o "$work/start.o"
m68k-linux-gnu-ld -T "$work/flat.ld" -e 0 "$work/start.o" "$work/program.o" \
  -o "$work/program"
m68k-linux-gnu-objcopy -O binary -j .text "$work/program" "$work/flat"
# the header of a program: a mark, the size of its text, and that nothing in it
# depends on where it is loaded
python3 -I - "$work/flat" "$2" << 'END'
import pathlib
import struct
import sys

text = pathlib.Path(sys.argv[1]).read_bytes()
header = struct.pack(">HIIIIIIH", 0x601A, len(text), 0, 0, 0, 0, 0, 0)
pathlib.Path(sys.argv[2]).write_bytes(header + text + bytes(4))
END
