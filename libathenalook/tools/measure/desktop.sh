#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Inside the container: takes pictures of the Athena widgets and, with twm in
# the configuration it comes with, of a window, on a screen without a monitor.
# Usage: desktop.sh <controls|reverse|menu|frame>
set -euo pipefail

what=$1
export DISPLAY=:7
Xvfb "$DISPLAY" -screen 0 800x600x24 -noreset > /dev/null 2>&1 &
sleep 1

picture() { import -window root "/out/$1.png"; }
at() { # <name>: the middle of a control
  read -r x y w h < <(sed -n "s/^$1 //p" "/out/$what.txt" | head -1)
  xdotool mousemove $((x + w / 2)) $((y + h / 2))
}

if [[ $what == frame ]]; then
  xsetroot -solid "#808080"
  twm > /dev/null 2>&1 &
  sleep 1
  athena-controls small -geometry +100+100 > /out/frame.txt &
  sleep 1
  athena-controls small -geometry +450+350 > /dev/null &
  sleep 1.5
  # the window under the mouse is the active one
  xdotool mousemove 250 200
  sleep 0.5
  picture frame-active
  xdotool mousemove 790 10
  sleep 0.5
  picture frame-inactive
  # a menu of twm
  xdotool mousemove 500 60 mousedown 1
  sleep 0.5
  xdotool mousemove 510 100
  sleep 0.5
  picture frame-menu
  exit
fi

xsetroot -solid "#808080"
if [[ $what == reverse ]]; then
  # the X Toolkit exchanges black and white
  athena-controls controls -rv > /out/reverse.txt &
else
  athena-controls "$what" > "/out/$what.txt" &
fi
sleep 1.5
xdotool mousemove 799 599
sleep 0.3
picture "$what"
[[ $what != reverse ]] || exit 0
if [[ $what == menu ]]; then
  at title
  sleep 0.3
  picture title-hover
  xdotool mousedown 1
  sleep 0.5
  picture menu-title
  read -r x y w h < <(sed -n "s/^title //p" /out/menu.txt | head -1)
  xdotool mousemove $((x + w / 2 + 2)) $((y + h + 12))
  sleep 0.5
  picture menu-item
  exit
fi
for control in button toggle-0 toggle-1 repeater field list scroll-bar; do
  at "$control"
  sleep 0.3
  picture "$control-hover"
  xdotool mousedown 1
  sleep 0.3
  picture "$control-pressed"
  xdotool mouseup 1
  sleep 0.3
  picture "$control-focus"
done
# a tool tip shows after a while
xdotool mousemove 700 550
sleep 0.3
at button
sleep 2.5
picture tip
