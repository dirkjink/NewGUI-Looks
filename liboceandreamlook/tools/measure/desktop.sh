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
# the theme itself, with other colors in the places of its own
theme=/usr/share/themes/LighthouseBlue/gtk-2.0/gtkrc
colors=()
case $2 in
  green) colors=(-e 's/#5f7ca8/#4e9a06/I') ;;
  dark)
    colors=(-e 's/#eeeee0/#3c3c38/I' -e 's/#ddddd0/#50504a/I'
      -e 's/#ccccc0/#34342f/I' -e 's/#fffff0/#62625c/I'
      -e 's/#d6d6d6/#454545/I' -e 's/#e6e6e0/#464640/I'
      -e 's/#e9e9e9/#30302e/I' -e 's/#000000/#e6e6e0/I'
      -e '/base.NORMAL/s/#f5f5f5/#242422/I')
    ;;
esac
sed -e '' ${colors[@]+"${colors[@]}"} "$theme" > "$HOME/theme"
cat > "$HOME/.gtkrc-2.0" << END
include "$HOME/theme"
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
set_key string theme Sandwish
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
