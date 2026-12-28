#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts KDE's window manager and draws the controls.
# Usage: desktop.sh light|dark
set -euo pipefail

export HOME=/tmp/home DISPLAY=:7 KDEHOME=/tmp/home/.kde
mkdir -p "$KDEHOME/share/config" /tmp/.ICE-unix

# The colors of KDE's schemes "Plastik" and "Dark Blue", in the order in which
# settings() names them
settings() {
  local -r names=(background foreground windowBackground windowForeground
    buttonBackground buttonForeground selectBackground selectForeground
    alternateBackground linkColor)
  local -r title_names=(activeBackground activeForeground inactiveBackground
    inactiveForeground)
  local -r contrast=$1
  shift
  echo "[General]"
  for name in "${names[@]}"; do
    echo "$name=$1"
    shift
  done
  echo "[WM]"
  for name in "${title_names[@]}"; do
    echo "$name=$1"
    shift
  done
  echo "[KDE]"
  echo "contrast=$contrast"
}
case "${1:?usage: desktop.sh light|dark}" in
  light)
    settings 7 239,239,239 0,0,0 255,255,255 0,0,0 221,223,228 0,0,0 \
      103,141,178 255,255,255 237,244,249 0,0,238 \
      65,142,220 255,255,255 157,170,186 221,221,221
    ;;
  dark)
    settings 8 66,103,148 255,255,255 0,42,78 220,220,220 66,103,148 \
      255,255,255 92,179,255 0,0,0 0,66,123 0,255,255 \
      65,101,148 255,255,255 66,103,148 0,42,78
    ;;
esac > "$KDEHOME/share/config/kdeglobals"

Xvfb "$DISPLAY" -screen 0 1200x900x24 > /tmp/xvfb.log 2>&1 &
for _ in $(seq 50); do
  [[ -S /tmp/.X11-unix/X7 ]] && break
  sleep 0.1
done
xsetroot -solid '#808080'
dcopserver --nosid > /tmp/dcop.log 2>&1
kbuildsycoca > /tmp/sycoca.log 2>&1
kwin > /tmp/kwin.log 2>&1 &
sleep 2

if ! python /measure/controls.py /out > /tmp/controls.log 2>&1; then
  cat /tmp/controls.log >&2
  exit 1
fi
