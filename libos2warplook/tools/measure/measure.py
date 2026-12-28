#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Takes the pictures of one kind of windows in OS/2, in run.sh's container.

Usage: measure.py controls|lists|frames

Copies the disk, puts the program in the place of the desktop, starts the
machine, and once its picture stands still brings it from there into every
state: by keys the program understands (controls.c) and the mouse's button.
"""

import pathlib
import re
import socket
import subprocess
import sys
import time

from PIL import Image, ImageChops

WORK = pathlib.Path("/work")
OUT = pathlib.Path("/out")
# where the first partition of a disk begins
PARTITION = "disk.raw@@32256"
# Drivers for networks, sound, telephones and power, which the machine does not
# have: without them it starts sooner, and none waits for an answer
UNUSED = re.compile(
    r"\\(IBMCOM|MPTN|MMOS2|SPCH_\w*|DMISL)\\"
    r"|\\(SMSTART\.EXE|HYBERSET\.EXE|V?APM\.SYS|V?COM\.SYS)", re.IGNORECASE)
CHANGED = {"SET RUNWORKPLACE=": "SET RUNWORKPLACE=C:\\START.EXE",
           "SET AUTOSTART=": "SET AUTOSTART=TASKLIST"}

# The states: a control's number for the focus, or a point to press the mouse at;
# "click" lets go again, and keys follow
STATES = {
    "controls": {
        "focus-button": 0, "focus-check": 5, "focus-radio": 8,
        "focus-spin": 15, "focus-drop": 16, "focus-slider": 18,
        "focus-tab": 27,
        "press-button": (60, 43), "press-default": (157, 43),
        "press-check": (35, 80), "press-radio": (304, 80),
        "press-spin-up": (462, 140), "press-spin-down": (454, 150),
        "press-drop": (118, 178), "open-drop": (118, 178, "click"),
        "press-slider": (114, 226), "press-arrow": (37, 280),
        "focus-field": (80, 143, "click"),
    },
    "lists": {
        "focus-list": (60, 80, "click"), "focus-tree": (254, 63, "click"),
        "press-sign": (243, 63), "focus-column": (410, 103, "click"),
    },
    "frames": {
        "press-close": (251, 174), "press-max": (287, 174),
        "press-min": (269, 174),
        "menu-file": (45, 192, "click"),
        "menu-last": (45, 192, "click", "up"),
        "menu-more": (45, 192, "click", "up", "up", "right"),
    },
}


def run(*command):
    # OS/2's partition has other values than mtools expects
    subprocess.run(command, check=True, cwd=WORK, stdout=subprocess.DEVNULL,
                   env={"PATH": "/usr/bin", "MTOOLS_SKIP_CHECK": "1"})


def fitted(config):
    """CONFIG.SYS with the program instead of the desktop."""
    lines = []
    for line in config.splitlines():
        for start, change in CHANGED.items():
            if line.upper().startswith(start):
                line = change
        if not (line.upper().startswith(("DEVICE", "RUN", "CALL"))
                and UNUSED.search(line)):
            lines.append(line)
    return "\r\n".join([*lines, ""])


def make_disk(what):
    run("qemu-img", "convert", "-O", "raw", "/disk", "disk.raw")
    run("mcopy", "-i", PARTITION, "::/CONFIG.SYS", "config")
    config = (WORK / "config").read_bytes().decode("latin-1")
    (WORK / "config").write_bytes(fitted(config).encode("latin-1"))
    (WORK / "mode").write_text(what)
    run("mattrib", "-i", PARTITION, "-r", "-h", "-s", "::/CONFIG.SYS")
    run("mcopy", "-o", "-i", PARTITION, "config", "::/CONFIG.SYS")
    run("mcopy", "-o", "-i", PARTITION, "mode", "::/MODE")
    run("mcopy", "-o", "-i", PARTITION, "/src/controls.exe", "::/START.EXE")
    # a format that keeps the machine's state too
    run("qemu-img", "convert", "-O", "qcow2", "disk.raw", "disk.qcow2")
    (WORK / "disk.raw").unlink()


class Machine:
    """A running machine, steered through QEMU's monitor."""

    def __init__(self):
        # kbd-throttle: OS/2 loses the keyboard when bytes come at once
        self.process = subprocess.Popen(
            ["qemu-system-i386", "-accel", "tcg", "-M", "pc", "-cpu", "pentium",
             "-m", "64", "-vga", "cirrus", "-display", "none", "-net", "none",
             "-global", "i8042.kbd-throttle=on",
             "-drive", "if=ide,index=0,format=qcow2,file=disk.qcow2",
             "-boot", "c", "-monitor", "unix:monitor,server,nowait"],
            cwd=WORK)
        self.monitor = socket.socket(socket.AF_UNIX)
        for _ in range(50):
            try:
                self.monitor.connect(str(WORK / "monitor"))
                break
            except OSError:
                time.sleep(0.2)
        self.answer()

    def answer(self):
        text = b""
        while not text.endswith(b"(qemu) "):
            more = self.monitor.recv(65536)
            if not more:
                raise RuntimeError("the machine is gone")
            text += more
        return text

    def say(self, command):
        self.monitor.sendall(command.encode() + b"\n")
        self.answer()

    def keys(self, *names):
        for name in names:
            self.say(f"sendkey {name}")
            time.sleep(0.15)

    def picture(self):
        self.say("screendump picture.ppm")
        with Image.open(WORK / "picture.ppm") as image:
            return image.convert("RGB")

    def wait(self):
        """Until the picture stands still with the program's face in it."""
        last, same = None, 0
        for _ in range(400):
            time.sleep(1.5)
            now = self.picture()
            same = same + 1 if last and now.tobytes() == last.tobytes() else 0
            last = now
            # the display shows 6 bits of a color
            if (same >= 5 and now.size == (640, 480) and
                    now.getpixel((370, 90)) == (0xCF, 0xCF, 0xCF)):
                return now
        now.save(OUT / "failed.png")
        raise RuntimeError("the program did not appear: see failed.png")

    def bring_into(self, state):
        self.say("loadvm ready")
        time.sleep(0.4)
        if isinstance(state, int):
            self.keys("f", *f"{state:02}")
            time.sleep(0.7)
            return self.picture()
        x, y, *then = state
        self.keys(*f"{x:03}{y:03}")
        time.sleep(0.4)
        self.say("mouse_button 1")
        time.sleep(0.7)
        if then:
            self.say("mouse_button 0")
            time.sleep(0.8)
            self.keys(*then[1:])
            time.sleep(0.5)
        image = self.picture()
        self.say("mouse_button 0")
        return image


def differs(one, other):
    """Whether two pictures differ in more than where the pointer is."""
    changed = ImageChops.difference(one, other)
    for place in ((316, 236, 332, 260), (0, 0, 12, 20)):
        changed.paste((0, 0, 0), place)
    return changed.getbbox() is not None


def main():
    what = sys.argv[1]
    make_disk(what)
    machine = Machine()
    rest = machine.wait()
    rest.save(OUT / f"{what}.png")
    machine.say("savevm ready")
    for name, state in STATES[what].items():
        # a key can get lost
        for _ in range(4):
            image = machine.bring_into(state)
            if differs(image, rest):
                break
        else:
            raise RuntimeError(f"nothing changed for {name}")
        image.save(OUT / f"{name}.png")
    machine.say("loadvm ready")
    machine.process.terminate()
    machine.process.wait()
    if what == "controls":
        run("qemu-img", "convert", "-O", "raw", "disk.qcow2", "disk.raw")
        run("mcopy", "-n", "-i", PARTITION, "::/VALUES", "values")
        (OUT / "values.txt").write_bytes((WORK / "values").read_bytes())


if __name__ == "__main__":
    main()
