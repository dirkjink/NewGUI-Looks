#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts an X server and Oroborus and has controls.py
# take the pictures.
# Usage: desktop.sh <scene>, see controls.py
# bash 2.05 knows no pipefail
set -eu

export HOME=/tmp/home DISPLAY=:7 LANG=C PATH=$PATH:/usr/X11R6/bin
mkdir -p "$HOME" /tmp/.X11-unix

Xvfb "$DISPLAY" -screen 0 1000x700x24 \
  -fp /usr/X11R6/lib/X11/fonts/misc,/usr/X11R6/lib/X11/fonts/75dpi > /tmp/xvfb.log 2>&1 &
for ((i = 0; i < 50; i++)); do
  [[ -S /tmp/.X11-unix/X7 ]] && break
  sleep 0.1
done
sleep 0.5
oroborus > /tmp/oroborus.log 2>&1 &
sleep 3

if ! python2.3 /measure/controls.py "$1" /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
[[ -z ${VERBOSE:-} ]] || tail -n 20 /tmp/*.log
