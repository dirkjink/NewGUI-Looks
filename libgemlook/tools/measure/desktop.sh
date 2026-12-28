#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Takes pictures of controls.c in run.sh's container, on a screen of its own.
# Usage: desktop.sh
set -euo pipefail

export DISPLAY=:7 HOME=/tmp SDL_AUDIODRIVER=dummy
Xvfb :7 -screen 0 900x600x24 > /dev/null 2>&1 &
sleep 0.7

mkdir /tmp/disk
bash /measure/build.sh /measure/controls.c /tmp/disk/CONTROLS.PRG
# the ST with its black and white screen of 640 x 400
hatari --confirm-quit off --tos /opt/emutos.img --machine st --mono \
  --memsize 4 --borders off --statusbar off --drive-led off --zoom 1 \
  --sound off --fast-boot on --harddrive /tmp/disk --auto 'C:\CONTROLS.PRG' \
  > /tmp/emulator.log 2>&1 &

# The emulator's window lies at 130, 100
shot() {
  import -window root -crop 640x400+130+100 +repage "$1"
}
picture() {
  sleep 0.4
  shot "/out/$1.png"
}
# Where the pointer is, which starts in the middle; the machine knows only how
# far the mouse moves
x=320
y=200
move() {
  local right down
  while ((x != $1 || y != $2)); do
    right=$(($1 - x)) down=$(($2 - y))
    right=$((right > 4 ? 4 : right < -4 ? -4 : right))
    down=$((down > 4 ? 4 : down < -4 ? -4 : down))
    xdotool mousemove_relative -- "$right" "$down"
    x=$((x + right)) y=$((y + down))
    sleep 0.02
  done
  sleep 0.3
}
# hold <name> <x> <y>: a picture while the button is down there
hold() {
  move "$2" "$3"
  xdotool mousedown 1
  picture "$1"
  move 500 190
  xdotool mouseup 1
  sleep 0.3
}

# until the dialog is there, whose frame is black at that point and white beside
# it, and nothing has changed for a while
last=
same=0
for ((i = 0; same < 3; i++)); do
  if ((i >= 80)); then
    cp /tmp/now.png /out/failed.png
    echo "the program did not appear: see failed.png" >&2
    exit 1
  fi
  sleep 0.5
  shot /tmp/now.png
  now=$(convert /tmp/now.png -depth 8 \
    -format '%[hex:p{300,200}] %[hex:p{300,198}] %#' info:)
  if [[ $now == "$last" && $now =~ ^(00)+\ (FF)+\  ]]; then
    same=$((same + 1))
  else
    same=0
  fi
  last=$now
done

# the emulator puts its pointer where that of the screen comes in
xdotool mousemove 450 300
sleep 0.3

move 500 190
picture controls
move 85 8
picture title
move 85 44
picture item
move 300 195
xdotool click 1
hold close 300 40
hold full 620 40
