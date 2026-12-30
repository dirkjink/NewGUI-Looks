#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the controls, menus and window frames of GNOME's theme Grand Canyon in
# its own colors, with a green accent and in dark colors, in the container image
# "grand-canyon-measure" (Dockerfile), each scene in one of its own.
# Usage: run.sh <directory for the results>, which gets the pictures and what
# GTK says about its sizes and colors (names.txt); prints the pixels in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

started=()
for scene in "controls default" "controls green" "controls dark" \
  "frames default" "widths default" "states default" "drags default"; do
  read -r name theme <<< "$scene"
  mkdir -p "$out/$theme"
  timeout 90 docker run --rm --init --network none --user "$(id -u):$(id -g)" \
    -v "$here:/measure:ro" -v "$out/$theme:/out" \
    grand-canyon-measure /bin/bash /measure/desktop.sh "$name" "$theme" &
  started+=($!)
done
for one in "${started[@]}"; do
  wait "$one"
done
cat "$out/default/drags.txt"
python3 -I "$here/report.py" "$out"
