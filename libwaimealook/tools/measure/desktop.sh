#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts an X server and Waimea and has controls.py
# take the pictures.
# Usage: desktop.sh <scene> <background>, see controls.py; the background is
# "picture" for that of the style, or a color such as ffffff
# bash 2.05 knows no pipefail
set -eu

export HOME=/tmp/home DISPLAY=:7 LANG=C PATH=$PATH:/usr/X11R6/bin
mkdir -p "$HOME" /tmp/.X11-unix "/out/$2"

# without all these depths libXrender does not draw anything translucent
Xvfb "$DISPLAY" -screen 0 1000x700x24 -pixdepths 1 4 8 15 16 24 32 \
  -fp /usr/X11R6/lib/X11/fonts/misc,/usr/X11R6/lib/X11/fonts/75dpi > /tmp/xvfb.log 2>&1 &
for ((i = 0; i < 50; i++)); do
  [[ -S /tmp/.X11-unix/X7 ]] && break
  sleep 0.1
done
sleep 0.5
python2.3 /measure/keys.py > /tmp/keys.log 2>&1 &
sleep 0.5
style=/usr/share/waimea/styles/Default.style
if [[ $2 != picture ]]; then
  # the same on a plain desktop
  grep -v rootCommand "$style" > /tmp/plain.style
  python2.3 - "$2" << 'E'
import sys
import pygtk
pygtk.require("2.0")
import gtk
p = gtk.gdk.Pixbuf(gtk.gdk.COLORSPACE_RGB, False, 8, 1000, 700)
p.fill(long(sys.argv[1] + "ff", 16))
p.save("/tmp/plain.png", "png")
E
  Esetroot -s /tmp/plain.png
  style=/tmp/plain.style
fi
waimea --stylefile="$style" > /tmp/waimea.log 2>&1 &
sleep 3

if ! python2.3 /measure/controls.py "$1" "/out/$2" > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
[[ -z ${VERBOSE:-} ]] || tail -n 20 /tmp/*.log
