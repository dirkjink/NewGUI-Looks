#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the theme of COSMIC, light and dark at once, in the container image
# "cosmic-measure" (Dockerfile). Usage: run.sh <directory for the results>
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

measure() {
  docker run --rm --network none -v "$out:/out" \
    cosmic-measure cosmic-measure "$1" /out > "$out/$1.txt"
  docker run --rm --network none -v "$here:/measure:ro" -v "$out:/out" \
    cosmic-measure dbus-run-session -- /measure/window.sh "$1" /out
}

measure light &
light=$!
measure dark
wait "$light"
