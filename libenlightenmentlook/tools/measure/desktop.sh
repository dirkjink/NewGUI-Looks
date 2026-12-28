#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Inside the container: starts Enlightenment on a screen without a monitor and
# takes pictures of a window on white.
# Usage: desktop.sh <palette> <frame|focus|scroll>
set -euo pipefail

palette=$1
what=$2
export DISPLAY=:7 E_START=1
Xvfb "$DISPLAY" -screen 0 1280x900x24 > /dev/null 2>&1 &
sleep 1
enlightenment -profile standard > "/tmp/enlightenment.log" 2>&1 &
sleep 8

show() { # <title> <x> <y> <width> <height> <content>
  efl-window "$palette" "$@" > /dev/null 2>&1 &
  sleep 2.5
}
picture() { import -window root "/out/$what-$palette-$1.png"; }
click() { # <x> <y>
  xdotool mousemove "$1" "$2"
  sleep 0.3
  xdotool click 1
  sleep 1
}

content=$what
[[ $what == frame ]] && content=empty
show Back 0 0 1280 850 white
show Title 400 300 420 260 "$content"
window=$(xdotool search --name '^Title$' | tail -1)
xdotool windowmove "$window" 400 300 windowraise "$window"
sleep 1
click 780 550

case $what in
  frame)
    picture active
    for button in close:12 maximize:41 minimize:64; do
      xdotool mousemove $((820 - ${button#*:})) 289
      sleep 0.7
      picture "${button%:*}-hover"
      xdotool mousedown 1
      sleep 0.5
      picture "${button%:*}-pressed"
      # let go beside it, which does nothing
      xdotool mousemove 780 550 mouseup 1
      sleep 0.4
    done
    show Other 900 100 200 100 empty
    click 1000 160
    picture inactive
    ;;
  focus)
    for number in 1 2 3 4; do
      xdotool key Tab
      sleep 0.8
      picture "$number"
    done
    xdotool mousemove 480 343
    sleep 2.5
    picture tool-tip
    ;;
  scroll)
    picture rest
    xdotool mousemove 718 340
    sleep 0.8
    picture hover
    xdotool mousedown 1
    sleep 0.6
    picture pressed
    ;;
esac
