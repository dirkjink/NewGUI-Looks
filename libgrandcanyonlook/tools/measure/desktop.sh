#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts an X server and the window manager and has
# controls.py or frames.py take the pictures.
# Usage: desktop.sh <controls|frames|widths|states|drags> <default|green|dark>:
# what to take, and the theme's colors, or others
# bash 2.05 knows no pipefail
set -eu

export HOME=/tmp/home DISPLAY=:7 LANG=C PATH=$PATH:/usr/X11R6/bin
mkdir -p "$HOME" /tmp/.X11-unix
cat > "$HOME/.gtkrc-2.0" << END
include "/usr/share/themes/Grand-Canyon/gtk-2.0/gtkrc"
gtk-font-name = "Bitstream Vera Sans 9"
gtk-xft-antialias = 0
gtk-xft-hinting = 1
gtk-xft-dpi = 98304
END

case $2 in
  green)
    cat >> "$HOME/.gtkrc-2.0" << END
style "other" {
  bg[SELECTED] = "#4e9a06"
  base[SELECTED] = "#4e9a06"
}
class "GtkWidget" style "other"
END
    ;;
  dark)
    cat >> "$HOME/.gtkrc-2.0" << END
style "other" {
  bg[NORMAL] = "#3c3c3c"
  bg[PRELIGHT] = "#484848"
  bg[ACTIVE] = "#303030"
  bg[INSENSITIVE] = "#363636"
  base[NORMAL] = "#262626"
  base[ACTIVE] = "#303030"
  base[PRELIGHT] = "#3c3c3c"
  base[INSENSITIVE] = "#262626"
  fg[NORMAL] = "#e6e6e6"
  fg[PRELIGHT] = "#e6e6e6"
  fg[ACTIVE] = "#e6e6e6"
  text[NORMAL] = "#e6e6e6"
  text[PRELIGHT] = "#e6e6e6"
  text[ACTIVE] = "#e6e6e6"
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
set_key string theme Smokey
set_key string button_layout menu:minimize,maximize,close
set_key bool titlebar_uses_system_font true
set_key int num_workspaces 1
metacity > /tmp/metacity.log 2>&1 &
sleep 2

script="frames.py $1"
[[ $1 == controls ]] && script=controls.py
# shellcheck disable=SC2086  # the name of a script and its argument
if ! python2.3 /measure/$script /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
