#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Inside the container: shows a window and then a menu under Deepin's window
# manager and takes pictures of the screen, at rest, with the mouse over each
# button of the title bar, with the button pressed, and without the focus.
# Usage: window.sh <light|dark>
set -euo pipefail

variant=$1
export DISPLAY=:9 XDG_CURRENT_DESKTOP=Deepin XDG_SESSION_TYPE=x11
export QT_QPA_PLATFORM="dxcb;xcb"

shot() { # <name>
  xwd -root -silent | magick xwd:- "/out/screen-$1-$variant.png"
}
# None of the programs says when it is ready
settle() { sleep "${1:-0.5}"; }

Xvfb "$DISPLAY" -screen 0 1000x700x24 +extension GLX > /dev/null 2>&1 &
settle 1
KWIN_COMPOSE=O2 LIBGL_ALWAYS_SOFTWARE=1 QT_QPA_PLATFORM=xcb \
  kwin_x11 --replace > /dev/null 2>&1 &
settle 4
deepin-measure "$variant" window &
window=$!
settle 4

xdotool mousemove 5 5
settle
shot active
for button in 715:minimize 765:maximize 815:close; do
  xdotool mousemove "${button%:*}" 175
  settle
  shot "hover-${button#*:}"
  xdotool mousedown 1
  settle
  shot "pressed-${button#*:}"
  xdotool mousemove 5 5 mouseup 1
  settle
done
xdotool mousemove 20 600 click 1
settle
shot inactive

kill "$window"
settle
deepin-measure "$variant" menu > /dev/null &
settle 4
shot menu
kill "$!"
