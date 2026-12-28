#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Takes pictures of Controls.java in run.sh's container, on a screen of its own.
# Usage: desktop.sh
set -euo pipefail

export DISPLAY=:7 HOME=/tmp
Xvfb :7 -screen 0 1080x760x24 > /dev/null 2>&1 &
sleep 0.7
# text without gray pixels, and no scaling: a pixel is a pixel
java -Dswing.aatext=false -Dsun.java2d.uiScale=1 /measure/Controls.java \
  > /out/names.txt 2> /tmp/errors.txt &

picture() {
  sleep 0.4
  import -window root "/out/$1.png"
}
# hold <name> <x> <y>: a picture while the button is down there
hold() {
  xdotool mousemove "$2" "$3"
  sleep 0.2
  xdotool mousedown 1
  picture "$1"
  xdotool mousemove 900 700 mouseup 1
  sleep 0.2
}

# until the frame is there, which is not black at that point, and nothing has
# changed for a while
last=
same=0
for ((i = 0; same < 3; i++)); do
  if ((i >= 60)); then
    cat /tmp/errors.txt >&2
    echo "the program did not appear" >&2
    exit 1
  fi
  sleep 0.5
  now=$(import -window root -depth 8 -format '%[hex:p{20,20}] %#' info:)
  if [[ $now == "$last" && ! $now =~ ^0+\  ]]; then
    same=$((same + 1))
  else
    same=0
  fi
  last=$now
done

picture controls
hold arrow 592 216
hold spinner 416 242
hold window 772 35
# the focus
for place in "check 52 152" "tab 480 395" "drop-down 124 248"; do
  read -r name x y <<< "$place"
  xdotool mousemove "$x" "$y" click 1
  sleep 0.2
  if [[ $name == drop-down ]]; then
    xdotool key Escape
  fi
  xdotool mousemove 900 700
  picture "$name"
done
xdotool mousemove 42 56 click 1
sleep 0.3
xdotool mousemove 60 78
picture menu
