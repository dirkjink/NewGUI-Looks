#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures XView's controls and olwm's window frames in the container image
# "open-look-measure" (Dockerfile), all at once.
# Usage: run.sh <directory for the results>, which gets the pictures; prints the
# pixels in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

pids=()
for what in states menus focus popup; do
  docker run --rm --init --platform linux/386 --network none \
    -v "$here:/measure:ro" -v "$out:/out" \
    open-look-measure timeout 90 bash /measure/desktop.sh "$what" &
  pids+=("$!")
done
for pid in "${pids[@]}"; do wait "$pid"; done
python3 -I "$here/report.py" "$out"
