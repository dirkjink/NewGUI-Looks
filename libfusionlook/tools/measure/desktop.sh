#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: draws the controls in light and in dark colors.
set -euo pipefail

export HOME=/tmp XDG_RUNTIME_DIR=/tmp/run DISPLAY=:7
mkdir -p -m 700 "$XDG_RUNTIME_DIR"
Xvfb "$DISPLAY" -screen 0 800x600x24 > /tmp/xvfb.log 2>&1 &
for _ in $(seq 50); do
  [[ -S /tmp/.X11-unix/X7 ]] && break
  sleep 0.1
done

# Only a desktop's theme lets a program choose dark colors
export QT_QPA_PLATFORM=xcb QT_QPA_PLATFORMTHEME=gnome
# Which then misses the desktop's services
export QT_LOGGING_RULES="qt.qpa.theme*=false"
for scheme in light dark; do
  mkdir -p "/out/$scheme"
  python3 -I /measure/controls.py "$scheme" "/out/$scheme"
done
