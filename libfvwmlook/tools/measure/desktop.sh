#!/bin/sh
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Inside OpenBSD: takes pictures of the window frames of fvwm in the
# configuration OpenBSD gives it, on a screen without a monitor. vm.py runs it.
set -eu

X=/usr/X11R6
export PATH="$PATH:$X/bin" DISPLAY=:7 HOME=/root
for program in probe window; do
  cc -O1 -Wall -Wextra -Werror -I$X/include -L$X/lib "$program.c" \
    -o "$program" -lXtst -lX11
done

uname -a
fvwm -version 2>&1 || true
Xvfb "$DISPLAY" -screen 0 1000x700x24 -noreset &
sleep 2
xsetroot -solid '#808080'
fvwm &
sleep 2
./window 60 60 Window &
sleep 1
./window 60 380 Other &
sleep 1
./window 480 380 Dialog transient &
sleep 2

# The window under the mouse is the active one. The frames begin at 60, 60 and
# 60, 380. What is pressed acts when it is let go, so each part of a window comes
# before the one that moves or hides the window.
./probe <<END
move 200 180
wait 400
shot out/active.ppm
move 950 30
wait 400
shot out/inactive.ppm
move 600 500
wait 400
shot out/dialog.ppm
move 200 180
wait 400
move 200 63
press 1
wait 400
shot out/border-pressed.ppm
release 1
wait 2000
move 200 180
wait 400
move 200 78
press 1
wait 400
shot out/title-pressed.ppm
release 1
wait 2000
move 200 180
wait 400
move 335 78
press 1
wait 400
shot out/minimize-pressed.ppm
release 1
wait 2000
move 200 500
wait 400
move 358 398
press 1
wait 400
shot out/maximize-pressed.ppm
END

# Other colors of the active window, each on a screen of its own, for the rule
# its light and dark lines follow
screen=10
for color in 000000 333333 bebebe ffffff 3a9104 f9e440 22aa99 ff8000; do
  (
    export DISPLAY=":$screen" HOME="/var/tmp/$color"
    mkdir -p "$HOME"
    sed "s/^HilightColor .*/HilightColor #bebebe #$color/" \
      $X/lib/X11/fvwm/.fvwmrc > "$HOME/.fvwmrc"
    Xvfb "$DISPLAY" -screen 0 420x300x24 -noreset &
    sleep 3
    fvwm &
    sleep 3
    ./window 60 60 Window &
    sleep 2
    printf 'move 200 180\nwait 800\nshot out/color-%s.ppm\n' "$color" | ./probe
  ) &
  pids="${pids:-} $!"
  screen=$((screen + 1))
done
wait $pids
