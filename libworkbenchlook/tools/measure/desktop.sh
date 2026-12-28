#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Takes pictures of AROS in run.sh's container, on a screen of its own.
# Usage: desktop.sh pressed|values|menus|window|files
#   pressed  the controls of GadTools, at rest and while the mouse holds them
#   values   the same with other values, and disabled
#   menus    a menu with an item under the mouse
#   window   a window with and without the focus, its buttons pressed
#   files    the window in which one chooses a file, which can be resized
set -euo pipefail

what=$1
# a point of the program's window that is black once it is there
case $what in
  pressed | values) program=Demos/gtdemo seen=340,280 ;;
  menus) program=Demos/menudemo seen=258,48 ;;
  window) program=Demos/window seen=178,200 ;;
  files) program=Demos/filereq seen=193,300 ;;
  *)
    echo "usage: desktop.sh pressed|values|menus|window|files" >&2
    exit 2
    ;;
esac

export DISPLAY=:7 HOME=/tmp LIBGL_ALWAYS_SOFTWARE=1
Xvfb :7 -screen 0 1100x900x24 > /dev/null 2>&1 &
sleep 0.7

cp -r /opt/aros /tmp/machine
chmod -R u+w /tmp/machine
python3 -I /measure/prefs.py /tmp/machine/Prefs/Env-Archive/SYS
echo "Run <NIL: >NIL: SYS:$program" > /tmp/machine/S/User-Startup
cat > /tmp/machine.fs-uae << 'END'
[fs-uae]
amiga_model = A1200
cpu = 68040-nommu
zorro_iii_memory = 65536
kickstart_file = /tmp/machine/boot/amiga/aros-rom.bin
kickstart_ext_file = /tmp/machine/boot/amiga/aros-ext.bin
hard_drive_0 = /tmp/machine
base_dir = /tmp/emulator
window_width = 752
window_height = 576
zoom = full
texture_filter = nearest
keep_aspect = 0
floppy_drive_volume = 0
END
fs-uae /tmp/machine.fs-uae > /tmp/emulator.log 2>&1 &

# The emulator's window lies at 174, 162
shot() {
  import -window root -crop 752x576+174+162 +repage "$1"
}
picture() {
  sleep 0.5
  shot "/out/$1.png"
}
# Where the pointer is: it is the only red on the screen
x=0
y=0
locate() {
  local box
  shot /tmp/pointer.png
  box=$(convert /tmp/pointer.png -fill black +opaque '#BB0000' \
    -format '%@' info: 2> /dev/null)
  IFS=x+ read -r _ _ x y <<< "$box"
}
# move <x> <y>: to that point of the picture. The machine knows only how far the
# mouse moves, and loses some of it: look where the pointer is, and go on. Up
# and down it goes two lines at a time.
move() {
  local right down try
  for ((try = 0; try < 8; try++)); do
    locate
    if ((x == $1 && y >= $2 - 1 && y <= $2 + 1)); then
      return
    fi
    while ((x != $1 || y != $2)); do
      right=$(($1 - x)) down=$(($2 - y))
      right=$((right > 5 ? 5 : right < -5 ? -5 : right))
      down=$((down > 5 ? 5 : down < -5 ? -5 : down))
      xdotool mousemove_relative -- "$right" "$down"
      x=$((x + right)) y=$((y + down))
      sleep 0.01
    done
    sleep 0.25
  done
  echo "$what: the pointer does not get to $1, $2" >&2
  exit 1
}
click() {
  move "$1" "$2"
  xdotool mousedown 1
  sleep 0.15
  xdotool mouseup 1
  sleep 0.3
}
# hold <name> <x> <y>: a picture while the button is down there
hold() {
  move "$2" "$3"
  xdotool mousedown 1
  picture "$1"
  move 600 400
  xdotool mouseup 1
  sleep 0.3
}

# until the program's window is there and nothing has changed for a while
last=
same=0
for ((i = 0; same < 3; i++)); do
  if ((i >= 80)); then
    cp /tmp/now.png "/out/$what-failed.png"
    echo "the window did not appear: see $what-failed.png" >&2
    exit 1
  fi
  sleep 0.7
  shot /tmp/now.png
  now=$(convert /tmp/now.png -format "%[hex:p{$seen}] %#" info:)
  if [[ $now == "$last" && $now == 000000* ]]; then
    same=$((same + 1))
  else
    same=0
  fi
  last=$now
done

# the emulator takes the mouse at a click
xdotool mousemove 500 450
xdotool click 1
sleep 0.5

case $what in
  pressed)
    click 300 250
    move 600 340
    picture controls
    hold button 320 65
    hold popup 320 196
    hold arrow 472 293
    ;;
  values)
    click 290 162
    click 540 237
    move 600 340
    picture values
    click 404 65
    move 600 340
    picture disabled
    ;;
  menus)
    click 130 41
    move 95 41
    xdotool mousedown 3
    picture title
    move 95 104
    picture item
    xdotool mouseup 3
    ;;
  window)
    click 230 200
    move 600 400
    picture window
    hold close 181 150
    hold zoom 250 150
    hold depth 265 150
    click 600 400
    picture behind
    ;;
  files)
    move 600 500
    picture files
    ;;
esac
