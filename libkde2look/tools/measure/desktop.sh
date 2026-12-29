#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts KDE's window manager, builds controls.cpp and
# has it draw the controls.
# Usage: desktop.sh default|green|dark
# bash 2.05 knows no pipefail
set -eu

export HOME=/tmp/home DISPLAY=:7 KDEHOME=/tmp/home/.kde LANG=C
export PATH=$PATH:/usr/X11R6/bin
mkdir -p "$KDEHOME/share/config" /tmp/.ICE-unix /tmp/.X11-unix
chmod 1777 /tmp/.ICE-unix /tmp/.X11-unix || true

case ${1:?usage: desktop.sh default|green|dark} in
  default) ;;
  green)
    cat > "$KDEHOME/share/config/kdeglobals" << END
[General]
selectBackground=78,154,6
selectForeground=255,255,255
[WM]
activeBackground=78,154,6
activeBlend=78,154,6
activeForeground=255,255,255
END
    ;;
  dark)
    cat > "$KDEHOME/share/config/kdeglobals" << END
[General]
background=60,60,60
foreground=230,230,230
buttonBackground=60,60,60
buttonForeground=230,230,230
windowBackground=38,38,38
windowForeground=230,230,230
END
    ;;
esac

g++ -O1 -I/usr/include/qt -I/usr/include/kde -I/usr/X11R6/include \
  /measure/controls.cpp -o /tmp/controls -L/usr/X11R6/lib \
  -lkdeui -lkdecore -lDCOP -lqt -lXtst -lXext -lX11 > /tmp/build.log 2>&1 ||
  { cat /tmp/build.log >&2; exit 1; }

Xvfb "$DISPLAY" -screen 0 1200x900x24 > /tmp/xvfb.log 2>&1 &
for ((i = 0; i < 50; i++)); do
  [[ -S /tmp/.X11-unix/X7 ]] && break
  sleep 0.1
done
sleep 0.5
dcopserver --nosid > /tmp/dcop.log 2>&1
kbuildsycoca > /tmp/sycoca.log 2>&1 || true
kwin > /tmp/kwin.log 2>&1 &
sleep 3
xsetroot -solid '#808080'

if ! /tmp/controls /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
