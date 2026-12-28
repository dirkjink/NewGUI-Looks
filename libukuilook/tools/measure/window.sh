#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Inside the container: takes a picture of a window under UKUI's compositor,
# which runs in the window of another one that needs no screen.
# Usage: window.sh <light|dark> <window|inactive>
set -euo pipefail

sockets() {
  find "$XDG_RUNTIME_DIR" -name 'wayland-*' ! -name '*.lock' -printf '%f\n'
}
# None of the programs says when it is ready
printf 'output HEADLESS-1 resolution 1100x800\n' > /tmp/sway.conf
WLR_BACKENDS=headless WLR_LIBINPUT_NO_DEVICES=1 \
  WLR_RENDER_DRM_DEVICE=/dev/dri/renderD128 \
  sway -c /tmp/sway.conf > /dev/null 2>&1 &
sleep 2
outer=$(sockets)
WAYLAND_DISPLAY=$outer KYWC_RENDERER=gles2 kylin-wlcom -d > /dev/null 2>&1 &
sleep 4
WAYLAND_DISPLAY=$(sockets | grep -vx "$outer")
export WAYLAND_DISPLAY
QT_QPA_PLATFORM=wayland ukui-measure "$1" "$2" > /dev/null 2>&1 &
sleep 4
timeout 5 grim "/out/screen-$2-$1.png"
