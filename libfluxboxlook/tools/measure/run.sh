#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the window frames, the menus and the bar of Fluxbox with the font of
# the other looks, with green title bars, and as it is with its own font, in the
# container image "fluxbox-measure" (Dockerfile).
# Usage: run.sh <directory for the results>, which gets the pictures; prints
# the pixels in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

started=()
for theme in default green glisp; do
  mkdir -p "$out/$theme"
  timeout 70 docker run --rm --init --network none --user "$(id -u):$(id -g)" \
    -v "$here:/measure:ro" -v "$out/$theme:/out" \
    fluxbox-measure /bin/bash /measure/desktop.sh "$theme" &
  started+=($!)
done
for one in "${started[@]}"; do
  wait "$one"
done
python3 -I "$here/report.py" "$out"
