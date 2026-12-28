#!/bin/sh
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Inside NetBSD: takes pictures of the window frames of ctwm in the
# configuration NetBSD gives it, on a screen without a monitor. vm.py runs it.
set -eu

X=/usr/X11R7
export PATH="$PATH:$X/bin" DISPLAY=:7 HOME=/root
for program in probe window; do
  cc -O1 -Wall -Wextra -Werror -I$X/include -L$X/lib -Wl,-R$X/lib \
    "$program.c" -o "$program" -lXtst -lX11
done

# made here, as servers that start at the same time would all try to
mkdir -p -m 1777 /tmp/.X11-unix

uname -a
ctwm --version

# Other colors of the active window, each on a screen of its own, for the rule
# its light and dark lines follow. The configuration gives screens of another
# size other fonts and edges.
screen=10
for color in 000000 333333 bebebe ffffff 3a9104 f9e440 22aa99 ff8000; do
  (
    export DISPLAY=":$screen" HOME="/var/tmp/$color"
    mkdir -p "$HOME"
    sed "s/^  BorderColor .*/  BorderColor \"#$color\"/" \
      /etc/X11/ctwm/system.ctwmrc > "$HOME/.ctwmrc"
    Xvfb "$DISPLAY" -screen 0 1000x700x24 -noreset &
    sleep 3
    ctwm -W &
    sleep 4
    ./window 160 60 Window &
    sleep 2
    printf 'move 300 180\nwait 800\nshot out/color-%s.ppm\n' "$color" | ./probe
  ) &
  pids="${pids:-} $!"
  screen=$((screen + 1))
done

Xvfb "$DISPLAY" -screen 0 1000x700x24 -noreset &
sleep 3
xsetroot -solid '#808080'
ctwm -W &
sleep 4
./window 60 60 Window &
sleep 1
./window 60 380 Other &
sleep 1
./window 480 380 Dialog transient &
sleep 2

# The window under the mouse is the active one. The frames begin at 60, 60 and
# 60, 380. A pressed button acts when it is let go, or opens the menu, which
# stays, so that comes last.
./probe <<END
move 200 180
wait 400
shot out/active.ppm
move 700 30
wait 400
shot out/inactive.ppm
move 600 500
wait 400
shot out/dialog.ppm
move 200 180
wait 400
move 200 72
press 1
wait 400
shot out/title-pressed.ppm
release 1
wait 800
move 334 72
press 1
wait 400
shot out/resize-pressed.ppm
release 1
wait 800
move 200 500
wait 400
move 353 392
press 1
wait 400
shot out/close-pressed.ppm
release 1
wait 800
move 200 180
wait 400
move 72 72
press 1
wait 400
shot out/menu-pressed.ppm
END
wait $pids
