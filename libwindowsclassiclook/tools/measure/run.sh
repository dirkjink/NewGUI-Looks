#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the controls and window frames Wine draws in the classic style of
# Windows in the container image "windows-classic-measure" (Dockerfile), all at
# once.
# Usage: run.sh <directory for the results>, which gets the pictures; prints the
# pixels of the edges and signs in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

pids=()
for what in controls states lists frames; do
  docker run --rm --network none -v "$here:/measure:ro" -v "$out:/out" \
    windows-classic-measure timeout 90 bash /measure/desktop.sh "$what" &
  pids+=("$!")
done
for pid in "${pids[@]}"; do wait "$pid"; done
python3 -I "$here/report.py" "$out"
