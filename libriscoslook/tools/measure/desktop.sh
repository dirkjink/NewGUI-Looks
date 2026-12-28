#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Takes pictures of RISC OS in run.sh's container, on a screen of its own.
# Usage: desktop.sh controls|frames|setup
#   controls  the controls of controls.bas, pressed, with the focus, and a menu
#   frames    the same window with the button that iconises
#   setup     the mouse's settings, a program with sliders
set -euo pipefail

what=$1
export DISPLAY=:7 HOME=/tmp
Xvfb :7 -screen 0 1100x900x24 > /dev/null 2>&1 &
sleep 0.7

cp -r /opt/rpcemu /tmp/machine
cd /tmp/machine
sed -i 's/^model=.*/model=RPCSA/; s/^mem_size=.*/mem_size=128/' rpc.cfg
cp /src/controls.bas hostfs/Controls,fff

# what starts with the desktop
disc='HostFS::HostFS.$'
printf 'WimpMode X800 Y600 C16M\nRun %s.Start\n' "$disc" \
  > 'hostfs/!Boot/RO530Hook/Boot/Tasks/ZStart,feb'
program="WimpSlot -min 640K -max 640K\nBASIC -quit $disc.Controls\n"
# a point of the window and its color, once it is there
seen=(100 1 FFFFFF)
case $what in
  controls) ;;
  frames) program="Configure WimpIconiseButton On\n$program" ;;
  setup)
    program="Filer_Run $disc.!Boot.RO500Hook.Res.Configure.!MousSetup\n"
    seen=(300 39 FFFFFF)
    ;;
  *)
    echo "usage: desktop.sh controls|frames|setup" >&2
    exit 2
    ;;
esac
# shellcheck disable=SC2059 # the program is the format
printf "$program" > hostfs/Start,feb
# start from the disc: the byte of the machine's memory that names the file
# system says HostFS
printf '\231' | dd of=cmos.ram bs=1 seek=69 conv=notrunc 2> /dev/null

./rpcemu-recompiler > /tmp/machine.log 2>&1 &

# The machine's screen lies at 200, 220
shot() {
  import -window root -crop 800x600+200+220 +repage "$1"
}
picture() {
  sleep 0.5
  shot "/out/$1.png"
}
move() {
  xdotool mousemove $((200 + $1)) $((220 + $2))
  sleep 0.3
}
# The machine loses a click that is short
click() {
  xdotool mousedown "$1"
  sleep 0.2
  xdotool mouseup "$1"
  sleep 0.3
}
# hold <name> <x> <y>: a picture while the button is down there
hold() {
  move "$2" "$3"
  xdotool mousedown 1
  picture "$1"
  move 650 300
  xdotool mouseup 1
  sleep 0.2
}
color() {
  convert /tmp/now.png -format "%[hex:p{$1,$2}]" info: 2> /dev/null || true
}

for ((i = 0; ; i++)); do
  shot /tmp/now.png
  if [[ "$(color "${seen[0]}" "${seen[1]}")" == "${seen[2]}"* ]]; then
    break
  fi
  if ((i >= 80)); then
    cp /tmp/now.png "/out/$what-failed.png"
    echo "the window did not appear: see $what-failed.png" >&2
    exit 1
  fi
  sleep 0.5
done
sleep 2

move 700 300
picture "$what"
if [[ $what == controls ]]; then
  hold button 97 47
  hold default 187 47
  hold popup 366 118
  hold down 439 118
  hold up 455 118
  hold arrow 570 30
  move 110 118
  click 1
  move 700 300
  picture field
  move 300 400
  click 2
  picture menu
  move 620 82
  picture item
  move 672 148
  picture submenu
fi
