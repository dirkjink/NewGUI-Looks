#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the controls, menus and window frames of QtCurve in KDE 4, in KDE's own
# colors, with a green accent and in dark ones, in the container image
# "qtcurve-measure" (Dockerfile).
# Usage: run.sh <directory for the results>, which gets the pictures and what
# KDE says about its sizes and colors (names.txt); prints the pixels in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

started=()
for scheme in default green dark; do
  mkdir -p "$out/$scheme"
  timeout 120 docker run --rm --init --network none --user "$(id -u):$(id -g)" \
    -v "$here:/measure:ro" -v "$out/$scheme:/out" \
    qtcurve-measure bash /measure/desktop.sh "$scheme" &
  started+=($!)
done
for one in "${started[@]}"; do
  wait "$one"
done
python3 -I "$here/report.py" "$out"
