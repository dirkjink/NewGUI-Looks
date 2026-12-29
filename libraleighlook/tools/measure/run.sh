#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the controls, menus and window frames of GTK's own look Raleigh
# in its own colors, with other buttons in the title bar, with a green accent and
# in dark colors, in the container image "raleigh-measure" (Dockerfile).
# Usage: run.sh <directory for the results>, which gets the pictures and what
# GTK says about its sizes and colors (names.txt); prints the pixels in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

started=()
for theme in default buttons green dark; do
  mkdir -p "$out/$theme"
  timeout 90 docker run --rm --init --network none --user "$(id -u):$(id -g)" \
    -v "$here:/measure:ro" -v "$out/$theme:/out" \
    raleigh-measure /bin/bash /measure/desktop.sh "$theme" &
  started+=($!)
done
for one in "${started[@]}"; do
  wait "$one"
done
python3 -I "$here/report.py" "$out"
