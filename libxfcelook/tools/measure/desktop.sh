#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts an X server and the window manager and has
# controls.py take the pictures.
# Usage: desktop.sh <default|buttons|green|dark>: the colors of the theme, those
# with other buttons in the title bar, or other colors
# bash 2.05 knows no pipefail
set -eu

export HOME=/tmp/home DISPLAY=:7 LANG=C PATH=$PATH:/usr/X11R6/bin
mkdir -p "$HOME" /tmp/.X11-unix
# the theme with other colors
theme=/usr/share/themes/Xfce/gtk-2.0/gtkrc
mkdir -p "$HOME/.themes/Measured/gtk-2.0"
case $1 in
  default | buttons) sed "" "$theme" ;;
  green) sed "s/#606080/#4e9a06/" "$theme" ;;
  dark)
    sed -e "/^ *base\[NORMAL\]/s/#ffffff/#282624/" -e "s/#eae7e4/#3c3a38/" \
      -e "s/#bfbdbb/#2c2a28/" -e "s/#000000/#e6e6e6/" -e "s/#7f7f79/#8c8c86/" \
      "$theme"
    ;;
esac > "$HOME/.themes/Measured/gtk-2.0/gtkrc"
# xfwm4 starts the service that has Xfce's settings, and GTK obeys it
mkdir -p "$HOME/.xfce4/settings"
cat > "$HOME/.xfce4/settings/gtk.xml" << END
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE mcs-option SYSTEM "mcs-option.dtd">
<mcs-option>
  <option name="Gtk/FontName" type="string" value="Bitstream Vera Sans 9"/>
  <option name="Net/ThemeName" type="string" value="Measured"/>
</mcs-option>
END
# "buttons": a title bar with the buttons that NewGUI knows
if [[ $1 == buttons ]]; then
  cat > "$HOME/.xfce4/settings/xfwm4.xml" << END
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE mcs-option SYSTEM "mcs-option.dtd">
<mcs-option>
  <option name="Xfwm/ButtonLayout" type="string" value="|HMC"/>
</mcs-option>
END
fi
cat > "$HOME/.gtkrc-2.0" << END
gtk-theme-name = "Measured"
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

xfwm4 > /tmp/xfwm4.log 2>&1 &
sleep 2

if ! python2.3 /measure/controls.py /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
