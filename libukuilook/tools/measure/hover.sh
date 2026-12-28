#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Inside the container: takes a picture of a window under UKUI's compositor with
# the mouse over a button of its title bar.
# Usage: hover.sh <light|dark> <name of the picture> <the button's x>
set -euo pipefail

# None of the programs says when it is ready
Xvfb :9 -screen 0 1400x900x24 > /dev/null 2>&1 &
sleep 1
DISPLAY=:9 kylin-wlcom -d > /dev/null 2>&1 &
sleep 4
WAYLAND_DISPLAY=$(find "$XDG_RUNTIME_DIR" -name 'wayland-*' ! -name '*.lock' \
  -printf '%f\n')
export WAYLAND_DISPLAY
QT_QPA_PLATFORM=wayland ukui-measure "$1" window > /dev/null 2>&1 &
sleep 3

mkdir /tmp/picture
cd /tmp/picture
wlcctrl --mousemove "$3,69" > /dev/null 2>&1
sleep 0.5
timeout 5 wlcctrl --fullscreencapture picture.png > /dev/null 2>&1
mv ./*.png "/out/hover-$2-$1.png"
