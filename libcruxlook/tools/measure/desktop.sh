#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts an X server and the window manager and has
# controls.py take the pictures.
# Usage: desktop.sh <default|green|dark>: the theme's colors, or others
# bash 2.05 knows no pipefail
set -eu

export HOME=/tmp/home DISPLAY=:7 LANG=C PATH=$PATH:/usr/X11R6/bin
mkdir -p "$HOME" /tmp/.X11-unix
cat > "$HOME/.gtkrc-2.0" << END
include "/usr/share/themes/Crux/gtk-2.0/gtkrc"
gtk-font-name = "Bitstream Vera Sans 9"
gtk-xft-antialias = 0
gtk-xft-hinting = 1
gtk-xft-dpi = 98304
END

case $1 in
  green)
    # the engine takes its accent from here
    echo "#4e9a06" > "$HOME/.eazel-engine-color"
    ;;
  dark)
    cat >> "$HOME/.gtkrc-2.0" << END
style "other" {
  bg[NORMAL] = "#3c3b3a"
  bg[PRELIGHT] = "#4c4b49"
  bg[ACTIVE] = "#2e2d2c"
  bg[INSENSITIVE] = "#3c3b3a"
  base[NORMAL] = "#262524"
  base[INSENSITIVE] = "#3c3b3a"
  fg[NORMAL] = "#e6e6e6"
  fg[PRELIGHT] = "#ffffff"
  fg[ACTIVE] = "#e6e6e6"
  text[NORMAL] = "#e6e6e6"
}
class "GtkWidget" style "other"
END
    ;;
esac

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
set_key string theme Crux
set_key string button_layout menu:minimize,maximize,close
set_key bool titlebar_uses_system_font true
set_key int num_workspaces 1
metacity > /tmp/metacity.log 2>&1 &
sleep 2

if ! python2.3 /measure/controls.py /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
