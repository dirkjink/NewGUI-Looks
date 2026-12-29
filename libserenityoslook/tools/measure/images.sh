#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Makes what the emulator starts, in the container (Dockerfile), as root: the
# kernel and one disk image for each of the color schemes "Default" and "Dark",
# in /images
set -euo pipefail

export SERENITY_ARCH=x86_64
cd /serenity/Build/x86_64
SUDO_UID=0 SUDO_GID=0 SERENITY_SOURCE_DIR=/serenity SERENITY_TOOLCHAIN=GNU \
  bash /serenity/Meta/build-image-qemu.sh
mkdir -p /images
cp Kernel/Kernel.multiboot /images/kernel
cp --sparse=always _disk_image /images/Default
cp --sparse=always _disk_image /images/Dark

# the other scheme: one line of the window server's settings
settings=/etc/WindowServer.ini
debugfs -R "cat $settings" _disk_image 2> /dev/null \
  | sed 's/^Name=Default$/Name=Dark/' > /tmp/settings
grep -qx 'Name=Dark' /tmp/settings
debugfs -w -R "rm $settings" /images/Dark
debugfs -w -R "write /tmp/settings $settings" /images/Dark
debugfs -w -R "sif $settings mode 0100666" /images/Dark
debugfs -R "cat $settings" /images/Dark 2> /dev/null | grep -qx 'Name=Dark'
chmod a+r /images/*
