#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the controls, menus and window frames of 9front, with rio's own colors
# and with those of its option -b, in the container image "plan9-measure"
# (Dockerfile), each in a machine of its own without a network. Needs /dev/kvm.
# Usage: run.sh <directory for the results>, which gets the pictures; prints the
# pixels in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

started=()
for scheme in light dark; do
  mkdir -p "$out/$scheme"
  timeout 180 docker run --rm --init --network none \
    --user "$(id -u):$(id -g)" --device /dev/kvm \
    --group-add "$(stat -c %g /dev/kvm)" --tmpfs /work:mode=1777 \
    -v "$here:/measure:ro" -v "$out/$scheme:/out" \
    plan9-measure python3 -I /measure/measure.py "$scheme" &
  started+=($!)
done
for one in "${started[@]}"; do
  wait "$one"
done
python3 -I "$here/report.py" "$out"
