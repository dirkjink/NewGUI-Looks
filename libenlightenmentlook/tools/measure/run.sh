#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures Elementary's theme, its palettes "light" and "default" (dark), and
# Enlightenment's window frame in the container image "enlightenment-measure"
# (Dockerfile), all at once.
# Usage: run.sh <directory for the results>
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

contain() { # <command>
  docker run --rm --network none -v "$here:/measure:ro" -v "$out:/out" \
    enlightenment-measure timeout 90 dbus-run-session -- "$@"
}

pids=()
for palette in light default; do
  contain env ELM_DISPLAY=buffer ELM_ENGINE=buffer \
    efl-controls /out "$palette" 1 > "$out/$palette.txt" 2> /dev/null &
  pids+=("$!")
  for what in frame focus scroll; do
    contain bash /measure/desktop.sh "$palette" "$what" &
    pids+=("$!")
  done
done
for pid in "${pids[@]}"; do wait "$pid"; done
python3 -I "$here/report.py" "$out"
