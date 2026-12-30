#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the window frames of Metacity's theme AgingGorilla in GTK's own
# colors, with a green accent and in dark colors, in the container image
# "aginggorilla-measure" (Dockerfile), each scene in one of its own.
# Usage: run.sh <directory for the results>, which gets the pictures; prints
# what a drag does and the pixels in the pictures
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

started=()
for scene in "frames default" "frames green" "frames dark" "states default" \
  "drags default"; do
  read -r name theme <<< "$scene"
  mkdir -p "$out/$theme"
  timeout 70 docker run --rm --init --network none --user "$(id -u):$(id -g)" \
    -v "$here:/measure:ro" -v "$out/$theme:/out" \
    aginggorilla-measure /bin/bash /measure/desktop.sh "$name" "$theme" &
  started+=($!)
done
for one in "${started[@]}"; do
  wait "$one"
done
cat "$out/default/drags.txt"
python3 -I "$here/report.py" "$out"
