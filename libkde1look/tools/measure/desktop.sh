#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts KDE's window manager, builds controls.cpp and
# has it draw the controls.
# Usage: desktop.sh default|green|dark
# bash 1.14 knows no pipefail
set -eu

export HOME=/tmp/home DISPLAY=:7 KDEDIR=/usr LANG=C
export PATH=$PATH:/usr/X11R6/bin
mkdir -p "$HOME/.kde/share/config" /tmp/.X11-unix
chmod 1777 /tmp/.X11-unix || true

case ${1:?usage: desktop.sh default|green|dark} in
  default) ;;
  green)
    cat > "$HOME/.kderc" << END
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
    cat > "$HOME/.kderc" << END
[General]
background=60,60,60
foreground=230,230,230
windowBackground=38,38,38
windowForeground=230,230,230
END
    ;;
esac

g++ -O1 -I/usr/lib/qt-1.45/include -I/usr/include/kde -I/usr/X11R6/include \
  /measure/controls.cpp -o /tmp/controls -L/usr/lib/qt-1.45/lib \
  -L/usr/X11R6/lib -lkimgio -lkdeui -lkdecore -lqt \
  /usr/lib/libjpeg.so.62 /usr/lib/libtiff.so.3 /usr/lib/libpng.so.2 \
  /usr/lib/libz.so.1 \
  -lXtst -lXext -lX11 > /tmp/build.log 2>&1 ||
  { cat /tmp/build.log >&2; exit 1; }

# class 4, TrueColor: by default there is a table of colors, in which Qt 1 looks
# far behind its end
Xvfb "$DISPLAY" -cc 4 -screen 0 1200x900x24 > /tmp/xvfb.log 2>&1 &
i=0
while [ ! -S /tmp/.X11-unix/X7 ] && [ "$i" -lt 10 ]; do
  sleep 1
  i=$((i + 1))
done
sleep 1
kwm > /tmp/kwm.log 2>&1 &
sleep 3
xsetroot -solid '#808080'

if ! /tmp/controls /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
