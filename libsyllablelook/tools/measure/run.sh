#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the controls, menus and window frames of Syllable Desktop 0.6.7 in
# the container image "syllable-measure" (Dockerfile), all at once, each in a
# machine of its own without a network. Needs /dev/kvm.
# Usage: run.sh <directory for the results>, which gets the pictures; prints the
# pixels in them and what drags at the frame did
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

started=()
for scene in "plain controls-own" "states controls-own" "focus controls-own" \
  "frames frames-own" "drags frames-own" "sizes sizes-own" \
  "marked-controls controls-marked" "marked-frames frames-marked" \
  "right-side-corner frames-own" "lower-side-corner frames-own" \
  "left-side-corner frames-own" "left-side-upper-corner frames-own" \
  "upper-side-corner frames-own" "upper-side-right-corner frames-own" \
  "upper-depth frames-own"; do
  read -r what image <<< "$scene"
  timeout 120 docker run --rm --init --network none \
    --user "$(id -u):$(stat -c %g /dev/kvm)" --device /dev/kvm \
    --tmpfs /tmp:mode=1777 -v "$here:/measure:ro" -v "$out:/out" \
    syllable-measure \
    python3 -I /measure/measure.py "$what" "/images/$image.iso" /out &
  started+=("$!")
done
for one in "${started[@]}"; do
  wait "$one"
done
cat "$out/drags.txt"
for reach in "$out"/reach-*.txt; do
  echo "$(basename "$reach" .txt): $(cat "$reach") pixels"
done
python3 -I "$here/report.py" "$out"
