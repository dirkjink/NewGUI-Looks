#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Builds SerenityOS in the container (Dockerfile), as a user: its own script does
# not work as root
set -euo pipefail

MAKEJOBS=$(nproc)
export MAKEJOBS
cd /serenity
echo 'add_subdirectory(Controls)' >> Userland/Demos/CMakeLists.txt
# the program starts with the desktop
printf '\n[Controls]\nExecutable=/bin/Controls\nKeepAlive=false\n' \
  >> Base/home/anon/.config/SystemServer.ini
Meta/serenity.sh build x86_64 GNU
ninja -C Build/x86_64 install > /dev/null
