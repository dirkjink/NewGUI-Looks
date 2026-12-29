#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Runs SerenityOS in QEMU, moves the mouse and takes pictures, over QMP.

Usage: vm.py <color scheme> <directory for the pictures>

Runs in the container (Dockerfile), without a screen and without a network. The
disk image is not changed.
"""

import json
import pathlib
import socket
import subprocess
import sys
import time

from PIL import Image

WIDTH, HEIGHT = 1024, 768
SOCKET = pathlib.Path("/tmp/qmp")
# nothing lies there
ASIDE = (1000, 700)


class Machine:
    """The emulated computer."""

    def __init__(self, scheme, out):
        self.out = out
        self.process = subprocess.Popen([
            "qemu-system-x86_64", "-enable-kvm", "-cpu", "max,-x2apic",
            "-smp", "2", "-m", "2G", "-machine", "q35", "-snapshot",
            "-kernel", "/images/kernel", "-append", "hello root=nvme0:1:0",
            "-drive", f"file=/images/{scheme},if=none,format=raw,id=disk",
            "-device", "i82801b11-bridge,id=bridge",
            "-device", "nvme,serial=1,drive=disk,bus=bridge,"
                       "logical_block_size=4096,physical_block_size=4096",
            "-device", "virtio-vga", "-display", "none", "-nic", "none",
            "-audio", "none", "-serial", f"file:{out}/serial.txt",
            "-qmp", f"unix:{SOCKET},server,nowait"])
        for _ in range(100):
            if SOCKET.exists():
                break
            time.sleep(0.1)
        connection = socket.socket(socket.AF_UNIX)
        connection.connect(str(SOCKET))
        self.stream = connection.makefile("rw")
        self.stream.readline()
        self.run("qmp_capabilities")

    def run(self, command, **arguments):
        json.dump({"execute": command, "arguments": arguments}, self.stream)
        self.stream.write("\n")
        self.stream.flush()
        while True:
            answer = json.loads(self.stream.readline())
            if "return" in answer:
                return
            if "error" in answer:
                raise SystemExit(str(answer))

    def send(self, *events):
        self.run("input-send-event", events=list(events))
        time.sleep(0.05)

    def move(self, x, y):
        def axis(name, value, size):
            place = (2 * value + 1) * 32768 // (2 * size)
            return {"type": "abs", "data": {"axis": name, "value": place}}

        self.send(axis("x", x, WIDTH), axis("y", y, HEIGHT))

    def press(self, down):
        self.send({"type": "btn", "data": {"button": "left", "down": down}})

    def click(self, x, y):
        self.move(x, y)
        self.press(True)
        self.press(False)

    def key(self, name):
        self.run("send-key", keys=[{"type": "qcode", "data": name}])
        time.sleep(0.15)

    def picture(self, name, wait=0.4):
        time.sleep(wait)
        raw = self.out / f"{name}.ppm"
        self.run("screendump", filename=str(raw))
        with Image.open(raw) as image:
            image.save(self.out / f"{name}.png")
        raw.unlink()


# What the mouse is moved to and pressed on: name, x, y
CONTROLS = [
    ("button", 80, 80),
    ("flat", 80, 230),
    ("check", 157, 81),
    ("radio", 258, 81),
    ("spin", 230, 217),
    ("combo", 229, 252),
    ("thumb", 428, 258),
    ("arrow", 367, 258),
    ("slider", 440, 199),
    ("title", 260, 340),
    ("minimize", 940, 30),
    ("maximize", 955, 30),
    ("close", 970, 30),
]


def measure(machine):
    """Takes the pictures."""
    # until the desktop and the program are there; only then is there a mouse
    time.sleep(10)
    machine.move(*ASIDE)
    machine.picture("plain")
    for name, x, y in CONTROLS:
        machine.move(x, y)
        machine.picture(f"{name}-over")
        # let go elsewhere, so that nothing happens; a spinner counts on while
        # it is held, but not yet after so short a time
        machine.press(True)
        machine.picture(f"{name}-down", 0.2)
        machine.move(*ASIDE)
        machine.press(False)
    for name, x, y in (("on", 80, 140), ("tab", 650, 82),
                       ("splitter", 232, 540)):
        machine.move(x, y)
        machine.picture(f"{name}-over")
    machine.move(80, 200)
    machine.picture("tip", 2)

    # a click gives the focus
    for name, x, y in (("table", 300, 429), ("field", 190, 191),
                       ("check", 157, 107)):
        machine.click(x, y)
        machine.move(*ASIDE)
        machine.picture(f"{name}-focus")

    machine.click(229, 282)
    machine.picture("list-open", 1)
    machine.key("esc")

    machine.click(38, 50)
    machine.picture("menu")
    for name, y in (("item", 71), ("disabled", 95), ("sub", 212)):
        machine.move(60, y)
        machine.picture(f"menu-{name}")
    machine.key("esc")
    machine.key("esc")

    # another window gets the focus
    machine.click(396, 755)
    machine.move(*ASIDE)
    machine.picture("inactive")


def main():
    scheme, out = sys.argv[1:]
    machine = Machine(scheme, pathlib.Path(out))
    try:
        measure(machine)
    finally:
        machine.process.kill()
        machine.process.wait()


if __name__ == "__main__":
    main()
