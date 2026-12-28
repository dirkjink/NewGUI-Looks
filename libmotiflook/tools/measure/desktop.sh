#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Inside the container: starts mwm on a screen without a monitor and takes
# pictures of Motif's controls and of a window.
# Usage: desktop.sh <controls|menu|frame>
set -euo pipefail

what=$1
export DISPLAY=:7
Xvfb "$DISPLAY" -screen 0 800x600x24 > /dev/null 2>&1 &
sleep 1

# The colors a CDE session gives its programs from its color sets, numbered from
# 1: 5 for windows, 6 for menus and dialogs, 4 for text, 1 for the highlight;
# Motif computes the shades of each. mwm gets 1 for the active window and 2 for
# the others, as CDE's window manager. The sets are those of CDE's default
# palette; the other settings are CDE's too.
xrdb() {
  XENVIRONMENT=/tmp/resources
  export XENVIRONMENT
  cat > "$XENVIRONMENT"
}
xrdb << 'RESOURCES'
*background: #c600b2d2a87e
*highlightColor: #ed00a8007000
*XmMenuShell*background: #49009200a700
*XmDialogShell*background: #49009200a700
*XmCascadeButton*background: #49009200a700
*bar.background: #49009200a700
*XmText*background: #68006f008200
*XmTextField*background: #68006f008200
*XmList*background: #68006f008200
*renderTable: all
*all.fontType: FONT_IS_XFT
*all.fontName: Noto Sans
*all.fontSize: 10
*enableThinThickness: True
*enableButtonTab: True
*enableDefaultButton: True
*enableEtchedInMenu: True
*enableMenuInCascade: True
*enableToggleVisual: True
*toolTipEnable: True
*enableToggleColor: True
Mwm*background: #9900991b99fe
Mwm*activeBackground: #ed00a8007000
Mwm*keyboardFocusPolicy: explicit
Mwm*clientAutoPlace: False
RESOURCES

picture() { import -window root "/out/$1.png"; }
at() { # <name>: the middle of a control
  read -r x y w h < <(sed -n "s/^$1 //p" "/out/$what.txt" | head -1)
  xdotool mousemove $((x + w / 2)) $((y + h / 2))
}

if [[ $what == frame ]]; then
  xsetroot -solid white 2> /dev/null || true
  mwm > /dev/null 2>&1 &
  sleep 1
  motif-controls small -geometry +100+100 > /tmp/frame.txt &
  sleep 1.5
  xdotool mousemove 250 200 click 1
  sleep 0.7
  picture frame-active
  for button in menu:14 minimize:285 maximize:301; do
    xdotool mousemove $((100 + ${button#*:})) 115
    sleep 0.3
    xdotool mousedown 1
    sleep 0.4
    picture "frame-${button%:*}"
    # let go beside it, which does nothing
    xdotool mousemove 250 250 mouseup 1
    sleep 0.4
  done
  motif-controls small -geometry +450+350 > /dev/null &
  sleep 1.5
  xdotool mousemove 600 450 click 1
  sleep 0.7
  picture frame-inactive
  exit
fi

motif-controls "$what" > "/out/$what.txt" &
sleep 2
xdotool mousemove 799 599
sleep 0.3
picture "$what"
if [[ $what == menu ]]; then
  at title
  xdotool mousedown 1
  sleep 0.7
  picture menu-title
  xdotool mouseup 1
  sleep 0.5
  read -r x y w h < <(sed -n "s/^title //p" /out/menu.txt | head -1)
  xdotool mousemove $((x + w / 2 + 2)) $((y + h + 10))
  sleep 0.7
  picture menu-item
  exit
fi
for control in button default check-0 check-1 radio-0 radio-1 arrow-up \
  scroll-bar scale field combo spin; do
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
# a tool tip shows after five seconds
xdotool mousemove 700 550
sleep 0.5
at button
sleep 6.5
picture tip
