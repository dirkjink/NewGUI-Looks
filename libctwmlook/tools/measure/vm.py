#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Runs NetBSD in QEMU, inside the container.

Usage: vm.py prepare <NetBSD's live image, compressed> <disk>
       vm.py measure <disk> <directory of the scripts> <directory for the results>

"prepare" unpacks the live image and replaces two of its files where they lie,
as Linux cannot write its file system: the boot menu, by one that uses the
serial port, and /etc/rc.local, by one that does what the host says. "measure"
starts it. The scripts are on a second disk, a tar archive without a file system;
what they wrote comes back on a third. The console goes to standard output.
"""

import gzip
import io
import mmap
import pathlib
import shutil
import subprocess
import sys
import tarfile
import tempfile
import threading

LIMIT = 150  # seconds
RESULTS_SIZE = 64 << 20

BOOT = (b"menu=Boot normally:rndseed /var/db/entropy-file;boot\n",
        b"""consdev=com0
menu=Boot:rndseed /var/db/entropy-file;boot
default=1
timeout=0
""")
RC_LOCAL = (b"#\t$NetBSD: rc.local,", b"""cd /var/tmp
if tar xf /dev/rld1d; then
  timeout 90 sh ./desktop.sh > out/log.txt 2>&1
  tar cf /dev/rld2d out
fi
shutdown -p now
""")


def replace(image, start, text):
    """Replaces the one file that begins with start by text, in its length."""
    at = image.find(start)
    end = image.find(b"\0", at)
    if at < 0 or len(text) > end - at:
        sys.exit(f"vm.py: no place for the file that begins with {start}")
    image[at:end] = text.ljust(end - at, b"\n")


def prepare(archive, disk):
    with gzip.open(archive) as source, open(disk, "wb") as target:
        shutil.copyfileobj(source, target, 1 << 22)
    with open(disk, "r+b") as file, mmap.mmap(file.fileno(), 0) as image:
        replace(image, *BOOT)
        replace(image, *RC_LOCAL)


def add(archive, name, data):
    member = tarfile.TarInfo(name)
    member.size = len(data)
    archive.addfile(member, io.BytesIO(data))


def qemu(disk, job, results):
    command = [
        "qemu-system-x86_64", "-enable-kvm", "-cpu", "host", "-smp", "4",
        "-m", "2048", "-display", "none", "-monitor", "none",
        "-serial", "stdio", "-nic", "none", "-device", "virtio-rng-pci",
        "-drive", f"file={disk},format=raw,if=virtio,snapshot=on",
        "-drive", f"file={job},format=raw,if=virtio",
        "-drive", f"file={results},format=raw,if=virtio"]
    with subprocess.Popen(command, stdin=subprocess.DEVNULL) as machine:
        limit = threading.Timer(LIMIT, machine.kill)
        limit.start()
        machine.wait()
        limit.cancel()
    if machine.returncode != 0:
        sys.exit("vm.py: the machine did not end by itself")


def measure(disk, scripts, directory):
    with tempfile.TemporaryDirectory() as name:
        job = pathlib.Path(name) / "job"
        results = pathlib.Path(name) / "results"
        with tarfile.open(job, "w", format=tarfile.USTAR_FORMAT) as archive:
            for file in [*scripts.glob("*.c"), scripts / "desktop.sh"]:
                add(archive, file.name, file.read_bytes())
            out = tarfile.TarInfo("out")
            out.type, out.mode = tarfile.DIRTYPE, 0o755
            archive.addfile(out)
        with open(results, "wb") as file:
            file.truncate(RESULTS_SIZE)
        qemu(disk, job, results)
        with tarfile.open(results, "r:") as archive:
            archive.extractall(directory, filter="data")


def main():
    if sys.argv[1] == "prepare":
        prepare(sys.argv[2], sys.argv[3])
    else:
        measure(sys.argv[2], pathlib.Path(sys.argv[3]),
                pathlib.Path(sys.argv[4]))


if __name__ == "__main__":
    main()
