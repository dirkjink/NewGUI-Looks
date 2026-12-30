# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Where Syllable starts a program: it finds the arguments and the environment
# above the return address, and its C library wants them with main.
    .text
    .globl _start
_start:
    xorl %ebp, %ebp
    movl 4(%esp), %esi
    movl 8(%esp), %ecx
    andl $0xfffffff0, %esp
    pushl %eax
    pushl %esp
    pushl $nothing
    pushl $nothing
    pushl %ecx
    pushl %esi
    pushl $main
    call __libc_start_main
    hlt
nothing:
    ret
    .section .note.GNU-stack, "", @progbits
