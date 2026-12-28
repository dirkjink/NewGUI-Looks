#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the theme of elementary OS, light and dark at once, in the container image
# "elementary-measure" (Dockerfile). Usage: run.sh <directory for the results>
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

measure() {
  docker run --rm --network none -v "$here:/measure:ro" -v "$out:/out" \
    elementary-measure dbus-run-session -- \
    xvfb-run -a -s "-screen 0 1600x1600x24" \
    python3 -I /measure/measure.py "$1" /out > "$out/$1.txt"
}

measure light &
light=$!
measure dark
wait "$light"
