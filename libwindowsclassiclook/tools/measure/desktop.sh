#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Inside the container: takes pictures of the controls and window frames Wine
# draws in the classic style of Windows, on a screen without a monitor.
# Usage: desktop.sh <controls|states|lists|frames>
set -euo pipefail

what=$1
page=$what
[[ $what != states ]] || page=controls
export DISPLAY=:7
Xvfb "$DISPLAY" -screen 0 1000x700x24 -noreset > /dev/null 2>&1 &
sleep 1
wine explorer /desktop=measure,1000x700 'Z:\src\controls.exe' "$page" \
  > /dev/null 2>&1 &

picture() { import -window root "/out/$1.png"; }
# Waits until the picture stays the same: Wine takes its time to start
last=
for _ in {1..40}; do
  sleep 1
  now=$(import -window root rgb:- | sha256sum)
  colors=$(import -window root -format %k info:)
  [[ $now != "$last" || $colors -lt 5 ]] || break
  last=$now
done
xdotool mousemove 990 690
sleep 0.3
picture "$what"

hold() { # <name> <x> <y>: under the mouse, pressed, and with the focus
  xdotool mousemove "$2" "$3"
  sleep 0.3
  picture "$1-hover"
  xdotool mousedown 1
  sleep 0.3
  picture "$1-pressed"
  xdotool mouseup 1
  sleep 0.3
  xdotool mousemove 990 690
  sleep 0.3
  picture "$1-focus"
}
case $what in
  states)
    hold button 57 31
    hold default 147 31
    hold check 30 68
    hold radio 300 68
    hold field 60 130
    hold spinner 423 126
    hold slider 100 212
    hold scroll-arrow 28 288
    hold scroll-thumb 90 288
    hold tab 260 361
    hold drop-down 110 170
    ;;
  lists)
    hold list 60 60
    hold tree 260 45
    hold column 400 30
    ;;
  frames)
    hold minimize 588 272
    hold close 628 272
    xdotool mousemove 354 291 mousedown 1
    sleep 0.5
    picture menu-title
    xdotool mousemove 400 330
    sleep 0.5
    picture menu-item
    ;;
esac
