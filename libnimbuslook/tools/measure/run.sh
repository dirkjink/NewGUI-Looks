#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the controls, menus and window frames of Nimbus in the container image
# "nimbus-measure" (Dockerfile).
# Usage: run.sh <directory for the results>, which gets the pictures and what
# Java says about its sizes and colors (*.txt); prints the pixels in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

docker run --rm --init --network none --user "$(id -u):$(id -g)" \
  -v "$here:/measure:ro" -v "$out:/out" \
  nimbus-measure timeout 60 bash /measure/desktop.sh
python3 -I "$here/report.py" "$out"
