#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the window frames and the menus of AfterStep in the container image
# "afterstep-measure" (Dockerfile), each scene in one of its own.
# Usage: run.sh <directory for the results>, which gets the pictures; prints
# the pixels in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

started=()
for scene in frames menus; do
  timeout 70 docker run --rm --init --network none --user "$(id -u):$(id -g)" \
    -v "$here:/measure:ro" -v "$out:/out" \
    afterstep-measure /bin/bash /measure/desktop.sh "$scene" &
  started+=($!)
done
for one in "${started[@]}"; do
  wait "$one"
done
[[ ! -f $here/report.py ]] || python3 -I "$here/report.py" "$out"
