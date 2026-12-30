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
include "/usr/share/themes/ThinIce/gtk-2.0/gtkrc"
gtk-font-name = "Bitstream Vera Sans 9"
gtk-xft-antialias = 0
gtk-xft-hinting = 1
gtk-xft-dpi = 98304
END

case $1 in
  green)
    cat >> "$HOME/.gtkrc-2.0" << END
style "other" {
  bg[SELECTED] = "#4e9a06"
  base[SELECTED] = "#4e9a06"
}
style "other-chosen" {
  bg[PRELIGHT] = "#4e9a06"
}
class "GtkWidget" style "other"
class "GtkProgressBar" style "other-chosen"
class "GtkMenuItem" style "other-chosen"
END
    ;;
  dark)
    cat >> "$HOME/.gtkrc-2.0" << END
style "other" {
  bg[NORMAL] = "#3c3c46"
  bg[PRELIGHT] = "#4a4a58"
  bg[ACTIVE] = "#2f2f38"
  bg[INSENSITIVE] = "#3c3c46"
  base[NORMAL] = "#26262e"
  base[ACTIVE] = "#2f2f38"
  base[PRELIGHT] = "#3c3c46"
  base[INSENSITIVE] = "#26262e"
  fg[NORMAL] = "#e6e6e6"
  fg[PRELIGHT] = "#e6e6e6"
  fg[ACTIVE] = "#e6e6e6"
  fg[INSENSITIVE] = "#8c8c96"
  text[NORMAL] = "#e6e6e6"
  text[PRELIGHT] = "#e6e6e6"
  text[ACTIVE] = "#e6e6e6"
  text[INSENSITIVE] = "#8c8c96"
}
style "other-progress" {
  bg[NORMAL] = "#2f2f38"
}
class "GtkWidget" style "other"
class "GtkProgressBar" style "other-progress"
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
set_key string theme Simple
set_key string button_layout menu:minimize,maximize,close
set_key bool titlebar_uses_system_font true
set_key int num_workspaces 1
metacity > /tmp/metacity.log 2>&1 &
sleep 2

if ! python2.3 /measure/controls.py /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
