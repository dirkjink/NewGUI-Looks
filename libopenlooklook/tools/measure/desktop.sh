#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Inside the container: takes pictures of XView's controls and of olwm's window
# frames, on a screen without a monitor.
# Usage: desktop.sh <states|menus|focus|popup>
set -euo pipefail

export DISPLAY=:7
Xvfb "$DISPLAY" -screen 0 900x700x24 > /dev/null 2>&1 &
sleep 1
xrdb -merge ~/.Xdefaults
olwm -3 -f > /dev/null 2>&1 &
sleep 1

mouse() { timeout 5 xdotool "$@"; }
aside() { mouse mousemove 850 650; }
picture() {
  sleep 0.4
  timeout 10 import -window root "/out/$1.png"
}
show() { # <controls|popup>
  openlook-controls "$1" > /dev/null 2>&1 &
  sleep 1.5
}
pressed() { # <name> <x> <y> [button]: a picture while the button is held
  mouse mousemove "$2" "$3"
  sleep 0.2
  mouse mousedown "${4:-1}"
  picture "$1"
  aside
  mouse mouseup "${4:-1}"
  sleep 0.2
}

case $1 in
  states)
    show controls
    aside
    picture inactive
    mouse mousemove 380 52 click 1
    aside
    picture active
    pressed button 93 94
    pressed default 186 94
    pressed check-off 72 137
    pressed check-on 137 137
    pressed choice 84 177
    pressed toggle-off 317 177
    pressed toggle-on 264 177
    pressed number-up 184 287
    pressed number-down 198 287
    pressed slider 118 327
    pressed elevator-up 194 440
    pressed elevator-box 194 455
    pressed elevator-down 194 470
    pressed elevator-end 194 427
    # away from the end, both arrows can be used
    for _ in 1 2; do
      mouse mousemove 194 470 click 1
      sleep 0.3
    done
    aside
    picture scrolled
    ;;
  menus)
    show controls
    mouse mousemove 380 52 click 1
    pressed menu 372 94 3
    pressed stack 120 217 3
    pressed window-menu 62 52 3
    mouse mousemove 372 94 mousedown 3
    sleep 0.5
    mouse mousemove 372 128
    picture menu-item
    mouse mousemove 372 164
    sleep 0.3
    mouse mousemove 410 164
    picture submenu
    aside
    mouse mouseup 3
    ;;
  focus)
    show controls
    mouse mousemove 150 252 click 1
    aside
    picture focus-0
    for i in $(seq 16); do
      mouse key Tab
      picture "focus-$i"
    done
    ;;
  popup)
    show popup
    mouse mousemove 490 52 click 1
    aside
    picture popup
    pressed pin 380 52
    ;;
  *)
    echo "desktop.sh: unknown part $1" >&2
    exit 2
    ;;
esac
