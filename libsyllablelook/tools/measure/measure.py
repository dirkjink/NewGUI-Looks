#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Starts Syllable in QEMU, moves the mouse and takes pictures.

Usage: measure.py <what> <image of the CD> <directory>

What: plain, states, focus, frames, drags, sizes, marked-controls, marked-frames
or a name in REACHES. The directory gets the pictures, drags.txt what a drag did
and reach-*.txt how far a part of the frame reaches.

Runs in the container (Dockerfile), without a screen and without a network.
"""

import pathlib
import socket
import subprocess
import sys
import time

from PIL import Image

MONITOR = "/tmp/monitor"
DISK = "/tmp/state.qcow2"
# nothing lies there
ASIDE = (1000, 740)

# What the mouse is moved to and pressed on: its tip covers what is to the
# right of and below it
CONTROLS = {
    "button": (110, 118), "default": (310, 118), "on": (410, 119),
    "check": (56, 154), "check-on": (175, 154), "radio": (51, 180),
    "spin-up": (464, 202), "spin-down": (464, 213),
    "slider": (102, 277), "bar": (632, 200), "bar-up": (632, 107),
    "bar-lane": (632, 250), "tab": (62, 355), "column": (150, 505),
    "file": (40, 72), "split": (611, 560),
}
# What opens and closes a row of the tree
LATCH = (338, 518)
FRAMES = {
    "close": (352, 52), "zoom": (326, 52), "depth": (300, 52),
    "menu": (76, 52), "behind-close": (252, 532),
}
# where a drag begins
DRAGS = {
    "title": (200, 47), "upper-edge": (200, 35), "left-edge": (55, 120),
    "right-edge": (364, 120), "lower-edge": (200, 214),
    "lower-right": (364, 214), "lower-left": (55, 214),
    "upper-left": (55, 35), "upper-right": (364, 35),
}
# How far a part of the frame reaches: from a point that belongs to it towards
# one that does not, and what a drag there moves
REACHES = {
    "right-side-corner": ((364, 214), (364, 125), "right +21, lower +24"),
    "lower-side-corner": ((364, 214), (210, 214), "right +21, lower +24"),
    "left-side-corner": ((55, 214), (55, 125), "left +21, lower +24"),
    "left-side-upper-corner": ((55, 35), (55, 125), "left +21, upper +24"),
    "upper-side-corner": ((55, 35), (210, 35), "left +21, upper +24"),
    "upper-side-right-corner": ((364, 35), (210, 35),
                                "upper +24, right +21"),
    "upper-depth": ((200, 35), (200, 47), "upper +24"),
}
# The window that is dragged, and its frame around the content
WINDOW = (55, 35, 365, 215)


class Machine:
    """The emulated computer, steered through QEMU's monitor."""

    def __init__(self, image, out):
        self.out = out
        self.at = [0, 0]
        # a disk that holds the state to go back to
        subprocess.run(["qemu-img", "create", "-q", "-f", "qcow2", DISK, "1G"],
                       check=True)
        self.process = subprocess.Popen([
            "qemu-system-i386", "-enable-kvm", "-cpu", "pentium3", "-m", "512",
            "-M", "pc", "-vga", "std", "-display", "none", "-nic", "none",
            "-boot", "d", "-cdrom", image,
            "-drive", f"file={DISK},if=none,id=state",
            "-monitor", f"unix:{MONITOR},server,nowait"])
        self.monitor = socket.socket(socket.AF_UNIX)
        for _ in range(100):
            try:
                self.monitor.connect(MONITOR)
                break
            except OSError:
                time.sleep(0.1)
        self.answer()

    def answer(self):
        text = b""
        while not text.endswith(b"(qemu) "):
            more = self.monitor.recv(65536)
            if not more:
                raise RuntimeError("the machine is gone")
            text += more

    def say(self, command):
        self.monitor.sendall(command.encode() + b"\n")
        self.answer()

    def move(self, x, y):
        # Syllable makes half as much again of every step, and rounds down
        while self.at != [x, y]:
            gaps = [there - here for here, there in zip(self.at, (x, y))]
            ways = [max(-60, min(60, int(gap / 3) * 3 or gap // abs(gap or 1)))
                    for gap in gaps]
            steps = [way if abs(way) < 3 else way * 2 // 3 for way in ways]
            self.say(f"mouse_move {steps[0]} {steps[1]}")
            self.at = [here + way for here, way in zip(self.at, ways)]
            time.sleep(0.02)

    def press(self, down):
        self.say(f"mouse_button {int(down)}")
        time.sleep(0.05)

    def click(self, x, y):
        self.move(x, y)
        self.press(True)
        self.press(False)

    def key(self, name):
        self.say(f"sendkey {name}")
        time.sleep(0.15)

    def seen(self):
        self.say("screendump /tmp/picture.ppm")
        with Image.open("/tmp/picture.ppm") as image:
            return image.convert("RGB")

    def picture(self, name, wait=0.3):
        time.sleep(wait)
        self.seen().save(self.out / f"{name}.png")

    def wait(self):
        """Until the windows are there and nothing changes any more."""
        last, same = b"", 0
        for _ in range(50):
            time.sleep(0.5)
            image = self.seen()
            now = image.tobytes()
            same = same + 1 if now == last and max(now) > 0 else 0
            last = now
            if same >= 4 and image.getpixel((150, 90)) != (0, 0, 0):
                return
        self.picture("failed")
        raise SystemExit("the windows did not appear: see failed.png")


def states(machine, places):
    for name, place in places.items():
        machine.move(*place)
        machine.picture(f"{name}-over")
        # let go elsewhere, so that nothing happens
        machine.press(True)
        machine.picture(f"{name}-down", 0.15)
        machine.move(*ASIDE)
        machine.press(False)
        time.sleep(0.1)


def focus(machine):
    """What has the focus, the menus and an open list."""
    machine.click(120, 208)
    machine.move(*ASIDE)
    machine.picture("field-focus")
    for i in range(15):
        machine.key("tab")
        machine.picture(f"focus-{i:02}", 0.1)
    machine.click(134, 247)
    machine.move(*ASIDE)
    machine.picture("drop-open", 0.5)
    machine.key("esc")
    machine.click(850, 600)
    machine.click(62, 72)
    machine.picture("menu-edit")
    machine.key("left")
    for i in range(5):
        machine.picture(f"menu-{i}", 0.2)
        machine.key("down")
    machine.key("right")
    machine.picture("menu-more")


def dragged(machine, x, y):
    """What a drag from \a x, \a y does: which edges move."""
    machine.say("loadvm rest")
    machine.at = list(ASIDE)
    machine.move(x, y)
    machine.press(True)
    machine.move(x + 21, y + 24)
    machine.press(False)
    machine.move(*ASIDE)
    time.sleep(0.3)
    image = machine.seen()
    # the line around the frame: the desktop is black, and nothing else is near
    line = (15, 32, 50)
    left = next(i for i in range(30, 500) if image.getpixel((i, 100)) == line)
    right = next(i for i in range(500, 30, -1)
                 if image.getpixel((i, 100)) == line)
    middle = (left + right) // 2
    top = next(i for i in range(5, 300)
               if image.getpixel((middle, i)) == line)
    bottom = next(i for i in range(400, 5, -1)
                  if image.getpixel((middle, i)) == line)
    now = (left, top, right + 1, bottom + 1)
    names = ("left", "upper", "right", "lower")
    return image, [f"{name} {there - here:+}"
                   for name, here, there in zip(names, WINDOW, now)
                   if there != here]


def drags(machine):
    """What a drag at each part of the frame does to the window."""
    machine.say("savevm rest")
    lines = []
    for name, place in DRAGS.items():
        image, moved = dragged(machine, *place)
        image.save(machine.out / f"drag-{name}.png")
        lines.append(f"{name}: {', '.join(moved) or 'nothing'}")
    (machine.out / "drags.txt").write_text("\n".join(lines) + "\n")


def reaches(machine, names):
    """How many pixels a part of the frame reaches, by halving."""
    machine.say("savevm rest")
    for name in names:
        (x, y), (x_end, y_end), wanted = REACHES[name]
        inside, outside = 0, abs(x_end - x) + abs(y_end - y)
        while outside - inside > 1:
            middle = (inside + outside) // 2
            at = (x + (x_end > x) * middle - (x_end < x) * middle,
                  y + (y_end > y) * middle - (y_end < y) * middle)
            moved = ", ".join(dragged(machine, *at)[1])
            if moved == wanted:
                inside = middle
            else:
                outside = middle
        (machine.out / f"reach-{name}.txt").write_text(f"{outside}\n")


def main():
    what, image, out = sys.argv[1:]
    machine = Machine(image, pathlib.Path(out))
    machine.wait()
    machine.move(*ASIDE)
    if what in ("plain", "sizes", "marked-controls", "marked-frames"):
        machine.picture(what)
    elif what == "states":
        states(machine, CONTROLS)
        machine.click(*LATCH)
        machine.move(*ASIDE)
        machine.picture("latch-closed")
    elif what == "focus":
        focus(machine)
    elif what == "frames":
        machine.picture("frames")
        states(machine, FRAMES)
    elif what == "drags":
        drags(machine)
    else:
        reaches(machine, [what])
    machine.process.terminate()


if __name__ == "__main__":
    main()
