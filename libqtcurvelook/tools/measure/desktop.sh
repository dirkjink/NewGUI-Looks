#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts KDE's window manager and draws the controls.
# Usage: desktop.sh default|green|dark
set -euo pipefail

export HOME=/tmp/home DISPLAY=:7 KDEHOME=/tmp/home/.kde
export KDE_FULL_SESSION=true KDE_SESSION_VERSION=4 LANG=C
export QT_PLUGIN_PATH=/usr/lib/kde4/plugins
mkdir -p "$KDEHOME/share/config" /tmp/.ICE-unix

# What one sets to have QtCurve; its own settings stay as they come
{
  echo "[General]"
  echo "widgetStyle=qtcurve"
  case "${1:?usage: desktop.sh default|green|dark}" in
    default) ;;
    green)
      echo "[Colors:Selection]"
      echo "BackgroundNormal=78,154,6"
      echo "ForegroundNormal=255,255,255"
      echo "[WM]"
      echo "activeBackground=78,154,6"
      echo "activeForeground=255,255,255"
      ;;
    dark)
      for part in Window Button; do
        echo "[Colors:$part]"
        echo "BackgroundNormal=60,60,60"
        echo "ForegroundNormal=230,230,230"
      done
      echo "[Colors:View]"
      echo "BackgroundNormal=38,38,38"
      echo "BackgroundAlternate=42,42,42"
      echo "ForegroundNormal=230,230,230"
      echo "[WM]"
      echo "activeBackground=60,60,60"
      echo "activeForeground=230,230,230"
      echo "inactiveBackground=60,60,60"
      echo "inactiveForeground=140,140,140"
      ;;
  esac
} > "$KDEHOME/share/config/kdeglobals"
# it would complain in front of everything that the container has no battery
cat > "$KDEHOME/share/config/kdedrc" << 'END'
[Module-powerdevil]
autoload=false
END
cat > "$KDEHOME/share/config/kwinrc" << 'END'
[Style]
PluginLib=kwin3_qtcurve
[Compositing]
Enabled=false
END

Xvfb "$DISPLAY" -screen 0 1200x900x24 > /tmp/xvfb.log 2>&1 &
for _ in $(seq 50); do
  [[ -S /tmp/.X11-unix/X7 ]] && break
  sleep 0.1
done
# the bus wants to know the name of whoever starts it
id -un > /dev/null 2>&1 ||
  echo "measure:x:$(id -u):$(id -g)::$HOME:/bin/bash" >> /etc/passwd
DBUS_SESSION_BUS_ADDRESS=$(dbus-daemon --session --fork --print-address)
export DBUS_SESSION_BUS_ADDRESS
kbuildsycoca4 > /tmp/sycoca.log 2>&1 || true
kwin --replace > /tmp/kwin.log 2>&1 &
sleep 4
xsetroot -solid '#808080'

if ! timeout 60 python /measure/controls.py /out > /tmp/controls.log 2>&1; then
  cat /tmp/controls.log >&2
  exit 1
fi
cat /tmp/controls.log
