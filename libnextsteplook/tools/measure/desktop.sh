#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container (run.sh): shows GNUstep's controls, its menu or Window
# Maker's frame on a screen of its own and takes pictures of them into /out.
# Usage: desktop.sh controls|menu|frame
set -euo pipefail

what=$1
export DISPLAY=:9
Xvfb :9 -screen 0 800x600x24 -nolisten tcp > /dev/null 2>&1 &
sleep 1
picture() { import -window root "/out/$1.png"; }

for setting in "NSFont NotoSans-Regular" "NSBoldFont NotoSans-Bold" \
  "NSFontSize 13" "GSSuppressAppIcon YES"; do
  read -r name value <<< "$setting"
  defaults write NSGlobalDomain "$name" "$value"
done

if [[ $what == frame ]]; then
  defaults write NSGlobalDomain GSX11HandlesWindowDecorations YES
  mkdir -p ~/GNUstep/Defaults
  # the size of the other measurements: 10 pt at 96 dpi
  sed 's/WindowTitleFont = .*/WindowTitleFont = "Noto Sans:bold:pixelsize=13";/' \
    /etc/GNUstep/Defaults/WindowMaker > ~/GNUstep/Defaults/WindowMaker
  wmaker > /tmp/wmaker.txt 2>&1 &
  sleep 3
fi
SHOW=$what gnustep-controls > "/out/$what.txt" 2> "/out/$what.log" &
sleep 4
xdotool mousemove 799 599
sleep 0.3
picture "$what"
if [[ $what == menu ]]; then
  # The first item opens its submenu while the button is held on it
  xdotool mousemove 30 30 mousedown 1
  sleep 0.7
  picture menu-open
  xdotool mousemove 30 50
  sleep 0.7
  picture menu-item
  xdotool mousemove 700 500 mouseup 1
fi
if [[ $what == frame ]]; then
  for button in "close 388 184" "minimize 111 184"; do
    read -r name x y <<< "$button"
    xdotool mousemove "$x" "$y" mousedown 1
    sleep 0.5
    picture "frame-$name"
    xdotool mousemove 700 100 mouseup 1
    sleep 0.3
  done
  xterm -geometry 20x5+500+400 &
  sleep 1.5
  xdotool mousemove 560 450 click 1
  sleep 0.7
  picture frame-inactive
fi
