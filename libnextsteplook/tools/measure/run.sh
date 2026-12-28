#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures GNUstep's controls and Window Maker's window frame in the container
# image "nextstep-measure" (Dockerfile), all at once.
# Usage: run.sh <directory for the results>, which gets the pictures; prints the
# colors in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

pids=()
for what in controls menu frame; do
  docker run --rm --network none -v "$here:/measure:ro" -v "$out:/out" \
    nextstep-measure timeout 90 bash /measure/desktop.sh "$what" &
  pids+=("$!")
done
for pid in "${pids[@]}"; do wait "$pid"; done
python3 -I "$here/report.py" "$out"
