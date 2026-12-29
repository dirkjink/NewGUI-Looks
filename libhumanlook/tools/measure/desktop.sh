#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts an X server and the window manager and has
# controls.py take the pictures.
# Usage: desktop.sh <default|green|dark>: the colors of the theme, or others

set -euo pipefail

export HOME=/tmp/home DISPLAY=:7 LANG=C PATH=$PATH
mkdir -p "$HOME" /tmp/.X11-unix
cat > "$HOME/.gtkrc-2.0" << END
gtk-theme-name = "Human"
gtk-font-name = "DejaVu Sans 9"
gtk-xft-antialias = 0
gtk-xft-hinting = 1
gtk-xft-dpi = 98304
END

# colors <chosen> <accent> <title bar> <window> <field> <text>: others than
# those of the theme
colors() {
  local scheme="fg_color:$6\\\\nbg_color:$4\\\\nbase_color:$5\\\\ntext_color:$6"
  scheme+="\\\\nselected_bg_color:$1\\\\nselected_fg_color:#000"
  scheme+="\\\\ntooltip_bg_color:#F5F5B5\\\\ntooltip_fg_color:#000"
  scheme+="\\\\norange_color:$2\\\\nmetacity_frame_color:$3"
  scheme+="\\\\nextra_view_widgets_color:#F5C07F"
  mkdir -p "$HOME/.themes/Human/gtk-2.0"
  sed "s/^gtk_color_scheme.*/gtk_color_scheme = \"$scheme\"/" \
    /usr/share/themes/Human/gtk-2.0/gtkrc > "$HOME/.themes/Human/gtk-2.0/gtkrc"
}
case $1 in
  green) colors "#b4e08c" "#4e9a06" "#4e9a06" "#efebe7" "#fff" "#101010" ;;
  dark) colors "#6b4a26" "#ff6d0c" "#cc863e" "#3c3a37" "#262422" "#e6e6e6" ;;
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
set_key string theme Human
set_key string button_layout menu:minimize,maximize,close
set_key bool titlebar_uses_system_font true
set_key int num_workspaces 1
metacity > /tmp/metacity.log 2>&1 &
sleep 2

if ! python2.5 /measure/controls.py /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
