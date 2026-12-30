#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the controls of WINGs and the menus and window frames of Window Maker
# in Debian's colors, and the frames with a green and a pale title bar, in the
# container image "windowmaker-measure" (Dockerfile).
# Usage: run.sh <directory for the results>, which gets the pictures; prints
# the pixels in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

started=()
for theme in default green pale; do
  mkdir -p "$out/$theme"
  timeout 60 docker run --rm --init --network none --user "$(id -u):$(id -g)" \
    -v "$here:/measure:ro" -v "$out/$theme:/out" \
    windowmaker-measure /bin/bash /measure/desktop.sh "$theme" &
  started+=($!)
done
for one in "${started[@]}"; do
  wait "$one"
done
python3 -I "$here/report.py" "$out"
