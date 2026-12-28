#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures Mint-Y, light and dark at once, in the container image
# "mint-measure" (Dockerfile): measure.py the controls, screen.py the window
# frame and what changes under the mouse. Usage: run.sh <directory for the results>
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

measure() { # <program> <theme>
  docker run --rm --network none -v "$here:/measure:ro" -v "$out:/out" \
    mint-measure dbus-run-session -- \
    xvfb-run -a -s "-screen 0 1600x1600x24 +extension GLX" \
    python3 -I "/measure/$1.py" "$2" /out > "$out/$1-$2.txt"
}

pids=()
for theme in Mint-Y-Aqua Mint-Y-Dark-Aqua; do
  for program in measure screen; do
    measure "$program" "$theme" &
    pids+=("$!")
  done
done
for pid in "${pids[@]}"; do wait "$pid"; done
