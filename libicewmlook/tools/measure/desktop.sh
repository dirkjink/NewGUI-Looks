#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts an X server and IceWM and has controls.py take
# the pictures.
# Usage: desktop.sh <default|green|dark>: the theme's colors, or others
# bash 2.05 knows no pipefail
set -eu

export HOME=/tmp/home DISPLAY=:7 LANG=C PATH=$PATH:/usr/X11R6/bin
mkdir -p "$HOME/.icewm" /tmp/.X11-unix
cat > "$HOME/.fonts.conf" << END
<fontconfig><match target="font">
<edit name="antialias"><bool>false</bool></edit>
</match></fontconfig>
END
cat > "$HOME/.icewm/preferences" << END
ShowAddressBar=1
TaskBarDoubleHeight=1
ConfirmLogout=1
MenuMouseTracking=1
WorkspaceNames=" 1 ", " 2 "
END
cat > "$HOME/.icewm/menu" << END
prog "Editor" - vi
prog "Terminal" - xterm
separator
menu "More" folder {
prog "One" - x
}
END

# others <face> <chosen> <text> <gray> <field>: the colors of all controls
others() {
  local name
  for name in NormalButton NormalMenu DefaultTaskBar NormalTaskBarApp ListBox \
    ScrollBar Dialog ToolTip Label MoveSizeStatus QuickSwitch; do
    echo "Color$name=\"$1\""
  done
  for name in ActiveBorder ActiveMenuItem ActiveButton ActiveTaskBarApp \
    ListBoxSelection ScrollBarSlider ScrollBarButton InputSelection; do
    echo "Color$name=\"$2\""
  done
  for name in NormalButtonText ActiveButtonText NormalMenuItemText \
    ActiveMenuItemText ListBoxText ListBoxSelectionText LabelText \
    ScrollBarArrow InputText ToolTipText; do
    echo "Color$name=\"$3\""
  done
  echo "ColorDisabledMenuItemText=\"$4\""
  echo "ColorInput=\"$5\""
}
case $1 in
  green) others rgb:dc/d9/d9 rgb:4e/9a/06 rgb:00/00/00 rgb:80/80/80 \
    rgb:ff/ff/ff > "$HOME/.icewm/prefoverride" ;;
  dark) others rgb:3c/3a/3a rgb:6b/62/57 rgb:e6/e6/e6 rgb:8c/8c/8c \
    rgb:26/24/24 > "$HOME/.icewm/prefoverride" ;;
esac

Xvfb "$DISPLAY" -screen 0 1000x700x24 > /tmp/xvfb.log 2>&1 &
for ((i = 0; i < 50; i++)); do
  [[ -S /tmp/.X11-unix/X7 ]] && break
  sleep 0.1
done
sleep 0.5
icewm > /tmp/icewm.log 2>&1 &
sleep 2

if ! python2.3 /measure/controls.py /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
