#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the window frames of Waimea in the container image
# "waimea-measure" (Dockerfile), each scene in one of its own.
# Usage: run.sh <directory for the results>, which gets the pictures; prints
# the pixels in them and what a drag does
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

started=()
# what is translucent is measured before three backgrounds
for scene in "frames picture" "frames 000000" "frames ffffff" \
  "menus picture" "menus 000000" "menus ffffff" \
  "states picture" "drags picture"; do
  read -r name background <<< "$scene"
  timeout 70 docker run --rm --init --network none --user "$(id -u):$(id -g)" \
    -v "$here:/measure:ro" -v "$out:/out" \
    waimea-measure /bin/bash /measure/desktop.sh "$name" "$background" &
  started+=($!)
done
for one in "${started[@]}"; do
  wait "$one"
done
cat "$out/picture/drags.txt"
python3 -I "$here/report.py" "$out"
