#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Runs OpenBSD in QEMU, inside the container.

Usage: vm.py install <disk>
       vm.py measure <disk> <directory of the scripts> <directory for the results>

"install" starts OpenBSD's installer over the network QEMU simulates and lets it
answer its questions from install.conf. "measure" starts the installed system,
which fetches desktop.sh and the C programs, runs them, and sends back what they
wrote. The console goes to standard output.
"""

import functools
import http.server
import io
import pathlib
import socketserver
import subprocess
import sys
import tarfile
import tempfile
import threading

SETS = pathlib.Path("/openbsd")
HERE = pathlib.Path(__file__).resolve().parent
RESULTS_PORT = 9000
LIMIT = 900  # seconds
# what the installer says when an answer is missing; it would wait for ever
FAILURE = b"failed; check /tmp/ai/ai.log"

# Run by the installer in the new system: at every start it does what the host
# says, and ends. Services that wait for a network are off.
INSTALL_SITE = """#!/bin/sh
cat >> /etc/rc.conf.local <<'END'
library_aslr=NO
ntpd_flags=NO
pflogd_flags=NO
slaacd_flags=NO
smtpd_flags=NO
sndiod_flags=NO
sshd_flags=NO
END
cat > /etc/rc.local <<'END'
cd /var/tmp
if ftp -V -o job.tgz http://10.0.2.2/job.tgz; then
  tar xzf job.tgz
  sh ./desktop.sh > out/log.txt 2>&1
  tar cf - out | nc -N 10.0.2.2 9000
fi
halt -p
END
"""


def add(archive, name, text, mode=0o644):
    data = text.encode()
    member = tarfile.TarInfo(name)
    member.size, member.mode = len(data), mode
    archive.addfile(member, io.BytesIO(data))


def serve(root):
    handler = functools.partial(http.server.SimpleHTTPRequestHandler,
                                directory=str(root))
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 80), handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()


def receive(directory):
    class Handler(socketserver.StreamRequestHandler):
        def handle(self):
            with tarfile.open(fileobj=self.rfile, mode="r|") as archive:
                archive.extractall(directory, filter="data")

    server = socketserver.TCPServer(("127.0.0.1", RESULTS_PORT), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()


def qemu(disk, *more, network=""):
    command = [
        "qemu-system-x86_64", "-enable-kvm", "-cpu", "host", "-m", "2048",
        "-display", "none", "-monitor", "none", "-serial", "stdio",
        "-no-reboot",
        "-device", "virtio-scsi-pci",
        "-drive", f"file={disk},format=qcow2,if=none,id=disk,cache=unsafe",
        "-device", "scsi-hd,drive=disk",
        "-netdev", f"user,id=net{network}",
        "-device", "virtio-net-pci,netdev=net", *more]
    with subprocess.Popen(command, stdin=subprocess.DEVNULL,
                          stdout=subprocess.PIPE) as machine:
        limit = threading.Timer(LIMIT, machine.kill)
        limit.start()
        failed = False
        for line in machine.stdout:
            sys.stdout.buffer.write(line)
            sys.stdout.flush()
            if FAILURE in line:
                failed = True
                machine.kill()
        limit.cancel()
    if failed or machine.returncode != 0:
        sys.exit("vm.py: the machine did not end by itself")


def install(disk):
    with tempfile.TemporaryDirectory() as name:
        root = pathlib.Path(name)
        tftp = root / "tftp"
        (tftp / "etc").mkdir(parents=True)
        # the name tells the installer to answer its questions itself
        (tftp / "auto_install").write_bytes((SETS / "pxeboot").read_bytes())
        (tftp / "bsd").write_bytes((SETS / "bsd.rd").read_bytes())
        (tftp / "etc/boot.conf").write_text(
            "stty com0 115200\nset tty com0\nboot tftp:/bsd\n")
        www = root / "www"
        sets = www / "sets"
        sets.mkdir(parents=True)
        (www / "install.conf").write_text((HERE / "install.conf").read_text())
        for file in SETS.iterdir():
            (sets / file.name).symlink_to(file)
        with tarfile.open(sets / "site80.tgz", "w:gz") as archive:
            add(archive, "./install.site", INSTALL_SITE, 0o755)
        (sets / "index.txt").write_text("".join(
            f"-rw-r--r--  1 0  0  {file.stat().st_size} Jan  1 00:00:00 2026 "
            f"{file.name}\n" for file in sorted(sets.iterdir())))
        serve(www)
        subprocess.run(["qemu-img", "create", "-q", "-f", "qcow2", disk, "40G"],
                       check=True)
        qemu(disk, "-boot", "n",
             network=f",tftp={tftp},bootfile=auto_install")
        # the first start, which makes keys, finds nothing to do
        qemu(disk)


def measure(disk, scripts, results):
    with tempfile.TemporaryDirectory() as name:
        www = pathlib.Path(name)
        with tarfile.open(www / "job.tgz", "w:gz") as archive:
            for file in [*scripts.glob("*.c"), scripts / "desktop.sh"]:
                add(archive, file.name, file.read_text("utf-8"))
            directory = tarfile.TarInfo("out")
            directory.type, directory.mode = tarfile.DIRTYPE, 0o755
            archive.addfile(directory)
        serve(www)
        receive(results)
        qemu(disk, "-snapshot")


def main():
    if sys.argv[1] == "install":
        install(sys.argv[2])
    else:
        measure(sys.argv[2], pathlib.Path(sys.argv[3]),
                pathlib.Path(sys.argv[4]))


if __name__ == "__main__":
    main()
