#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the controls, menus and window frames of AROS in the container image
# "workbench-measure" (Dockerfile), all at once.
# Usage: run.sh <directory for the results>, which gets the pictures; prints the
# pixels in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

pids=()
for what in pressed values menus window files; do
  docker run --rm --init --network none --user "$(id -u):$(id -g)" \
    -v "$here:/measure:ro" -v "$out:/out" \
    workbench-measure timeout 120 bash /measure/desktop.sh "$what" &
  pids+=("$!")
done
for pid in "${pids[@]}"; do wait "$pid"; done
python3 -I "$here/report.py" "$out"
