#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Runs 9front in a machine and takes the pictures main.rc asks for.

Usage: measure.py light|dark (in the container, see run.sh)
"""

import pathlib
import re
import socket
import subprocess
import sys
import tarfile
import time

from PIL import Image

WORK = pathlib.Path("/work")
OUT = pathlib.Path("/out")
PLAN9_INI = """\
bootargs=local!/dev/sdD0/data
nobootprompt=local!/dev/sdD0/data
cdboot=yes
user=glenda
mouseport=ps2
monitor=vesa
vgasize=1024x768x32
console=0
service=terminal
"""


def make_disk():
    """The programs and scripts as an archive on a disk of its own."""
    disk = WORK / "disk.img"
    with tarfile.open(disk, "w", format=tarfile.USTAR_FORMAT) as archive:
        for path in sorted(pathlib.Path("/measure").iterdir()):
            if path.suffix in (".c", ".rc"):
                archive.add(path, arcname=path.name)
    with disk.open("r+b") as file:
        file.truncate(4 << 20)
    return disk


def start(disk):
    (WORK / "plan9.ini").write_text(PLAN9_INI, encoding="ascii")
    return subprocess.Popen([
        "qemu-system-x86_64", "-accel", "kvm", "-cpu", "host", "-m", "1024",
        "-smp", "2", "-display", "none", "-vga", "std", "-net", "none",
        "-kernel", "/plan9/9pc64", "-initrd", str(WORK / "plan9.ini"),
        "-drive", "if=ide,index=2,media=cdrom,format=raw,readonly=on,"
        "file=/plan9/9front.iso",
        "-drive", f"if=ide,index=0,format=raw,file={disk}",
        "-serial", f"unix:{WORK}/serial,server,nowait",
        "-monitor", f"unix:{WORK}/monitor,server,nowait"])


def connect(name):
    end = time.monotonic() + 20
    while True:
        line = socket.socket(socket.AF_UNIX)
        try:
            line.connect(str(WORK / name))
            return line
        except OSError:
            line.close()
            if time.monotonic() > end:
                raise
            time.sleep(0.1)


class Serial:
    """The serial line of the machine, on which a shell runs."""

    def __init__(self):
        self.line = connect("serial")
        self.text = ""
        self.at = 0

    def until(self, pattern, seconds):
        """Waits for a pattern after the last one found."""
        end = time.monotonic() + seconds
        while not (found := re.compile(pattern).search(self.text, self.at)):
            self.line.settimeout(max(0.1, end - time.monotonic()))
            try:
                self.text += self.line.recv(65536).decode(errors="replace")
            except TimeoutError:
                if time.monotonic() > end:
                    raise TimeoutError(
                        f"no {pattern!r} after:\n{self.text[-1500:]}") from None
        self.at = found.end()
        return found

    def send(self, line):
        # the line loses signs that come at once
        for sign in line + "\n":
            self.line.sendall(sign.encode("ascii"))
            time.sleep(0.005)
        time.sleep(0.3)


def take_picture(monitor, name):
    screen = WORK / "screen.ppm"
    screen.unlink(missing_ok=True)
    monitor.sendall(f"screendump {screen}\n".encode("ascii"))
    end = time.monotonic() + 10
    while True:
        try:
            with Image.open(screen) as picture:
                picture.load()
                picture.save(OUT / f"{name}.png")
            return
        except (OSError, SyntaxError):  # not written to its end yet
            if time.monotonic() > end:
                raise
            time.sleep(0.05)


def main():
    machine = start(make_disk())
    try:
        serial = Serial()
        monitor = connect("monitor")
        serial.until("term% ", 60)
        # what is typed before the shell reads is lost: ask until it answers
        for _ in range(20):
            serial.send("echo REA''DY")
            try:
                serial.until(r"\nREADY", 1)
                break
            except TimeoutError:
                pass
        for line in ("mkdir -p /tmp/m", "cd /tmp/m", "tar xf /dev/sdC0/data",
                     f"rc main.rc {sys.argv[1]} &"):
            serial.send(line)
        while (name := serial.until(r"SHOT ([a-z-]+)\r?\n|ALLDONE", 40)[1]):
            take_picture(monitor, name)
    finally:
        machine.kill()
        machine.wait()


if __name__ == "__main__":
    main()
