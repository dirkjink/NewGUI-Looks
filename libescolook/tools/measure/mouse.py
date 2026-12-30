# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Moves the mouse of an X server and presses its buttons, by its extension
XTEST; the library for it is not among the packages. For Python 2.3."""

import socket
import struct


class Mouse:
    def __init__(self, display):
        self.line = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.line.connect("/tmp/.X11-unix/X%d" % display)
        self.line.send(struct.pack("<BxHHHHxx", ord("l"), 11, 0, 0, 0))
        head = self.read(8)
        assert ord(head[0]) == 1
        self.read(4 * struct.unpack("<H", head[6:8])[0])
        name = "XTEST"
        self.line.send(struct.pack("<BxHHxx", 98, 4, len(name)) +
                       name + "\0" * 3)
        answer = self.read(32)
        assert ord(answer[8]) == 1
        self.code = ord(answer[9])

    def read(self, count):
        data = ""
        while len(data) < count:
            data += self.line.recv(count - len(data))
        return data

    def fake(self, kind, detail, x, y):
        self.line.send(struct.pack("<BBHBBxxIIxxxxxxxxhhxxxxxxxx", self.code, 2,
                                   9, kind, detail, 0, 0, x, y))

    def move(self, x, y):
        self.fake(6, 0, x, y)

    def press(self):
        self.fake(4, 1, 0, 0)

    def release(self):
        self.fake(5, 1, 0, 0)
