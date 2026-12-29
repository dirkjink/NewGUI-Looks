#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts an X server and the window manager and has
# controls.py take the pictures.
# Usage: desktop.sh <name of the GTK theme>
set -euo pipefail

export HOME=/tmp/home DISPLAY=:7 LANG=en_US.UTF-8 PATH=$PATH:/usr/X11R6/bin
mkdir -p "$HOME" /tmp/.X11-unix
cat > "$HOME/.gtkrc-2.0" << END
gtk-theme-name = "$1"
gtk-font-name = "Bitstream Vera Sans 9"
gtk-xft-antialias = 0
gtk-xft-hinting = 1
gtk-xft-dpi = 98304
END

Xvfb "$DISPLAY" -screen 0 1200x900x24 > /tmp/xvfb.log 2>&1 &
for ((i = 0; i < 50; i++)); do
  [[ -S /tmp/.X11-unix/X7 ]] && break
  sleep 0.1
done
sleep 0.5

# set <type> <key> <value>: a setting of the window manager
set_key() {
  gconftool-2 --direct --config-source "xml:readwrite:$HOME/.gconf" \
    --type "$1" --set "/apps/metacity/general/$2" "$3" >> /tmp/gconf.log 2>&1
}
set_key string theme Bluecurve
set_key string button_layout menu:minimize,maximize,close
set_key bool titlebar_uses_system_font true
set_key int num_workspaces 1
metacity > /tmp/metacity.log 2>&1 &
sleep 2

if ! python /measure/controls.py /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
