#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Takes pictures of a window with the frame COSMIC's compositor draws, over
# white, with and without the focus. Runs in the container (run.sh), where the
# compositor is nested in another one that has no screen.
# Usage: window.sh light|dark <directory>
set -euo pipefail

mode=$1
out=$2
export HOME=/tmp/home-$mode XDG_RUNTIME_DIR=/tmp/run-$mode
export LIBGL_ALWAYS_SOFTWARE=1 ICED_BACKEND=tiny-skia
export WLR_BACKENDS=headless WLR_LIBINPUT_NO_DEVICES=1 WLR_RENDERER=pixman
mkdir -p "$HOME"
install -d -m 700 "$XDG_RUNTIME_DIR"
cosmic-measure "$mode" --install

cat > "$HOME/sway.conf" <<CONF
output HEADLESS-1 resolution 2800x1800 scale 2
default_border none
CONF

sway -c "$HOME/sway.conf" > "$HOME/sway.log" 2>&1 &
sleep 2
WAYLAND_DISPLAY=wayland-1 COSMIC_BACKEND=winit \
  cosmic-comp --no-xwayland > "$HOME/comp.log" 2>&1 &
sleep 5

inner() {
  WAYLAND_DISPLAY=wayland-2 "$@" > "$HOME/program.log" 2>&1 &
  sleep 6
}
inner foot --maximized -o colors.background=ffffff -o csd.preferred=none sleep 60
inner cosmic-files /usr/share
WAYLAND_DISPLAY=wayland-1 grim "$out/$mode-window-active.png"
# A small window takes the focus
inner foot -W 10x3 sleep 60
WAYLAND_DISPLAY=wayland-1 grim "$out/$mode-window-inactive.png"
kill $(jobs -p) 2> /dev/null || true
