#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures KDE's style Breeze or Oxygen, light and dark at once, in the
# container image "kde-measure" (Dockerfile).
# Usage: run.sh <directory for the results> [breeze|oxygen]
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results> [breeze|oxygen]}"
out=$(cd "$1" && pwd)
theme=${2:-breeze}

measure() {
  docker run --rm --network none -v "$here:/measure:ro" -v "$out:/out" \
    -e PYTHONPATH=/measure -e PYTHONDONTWRITEBYTECODE=1 \
    -e PYTHONWARNINGS=ignore::DeprecationWarning \
    kde-measure dbus-run-session -- sh -ec \
    'python3 /measure/measure.py "$0" "$1" /out; python3 /measure/titlebar.py "$0" "$1" /out' \
    "$theme" "$1" > "$out/$1.txt"
}

measure light &
light=$!
measure dark
wait "$light"
