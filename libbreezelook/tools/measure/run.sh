#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures Breeze, light and dark at once, in the container image
# "breeze-measure" (Dockerfile). Usage: run.sh <directory for the results>
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

measure() {
  docker run --rm --network none -v "$here:/measure:ro" -v "$out:/out" \
    -e PYTHONPATH=/measure -e PYTHONDONTWRITEBYTECODE=1 \
    -e PYTHONWARNINGS=ignore::DeprecationWarning \
    breeze-measure dbus-run-session -- sh -ec \
    'python3 /measure/measure.py "$0" /out; python3 /measure/titlebar.py "$0" /out' \
    "$1" > "$out/$1.txt"
}

measure light &
light=$!
measure dark
wait "$light"
