#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the controls, menus and the window frame of SerenityOS in two of its
# color schemes, in the container image "serenityos-measure" (Dockerfile). Needs
# KVM.
# Usage: run.sh <directory for the results>, which gets the pictures; prints the
# pixels in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

started=()
for scheme in Default Dark; do
  mkdir -p "$out/$scheme"
  timeout 100 docker run --rm --init --network none \
    --user "$(id -u):$(id -g)" \
    --device /dev/kvm --group-add "$(stat -c %g /dev/kvm)" \
    -v "$here:/measure:ro" -v "$out/$scheme:/out" \
    serenityos-measure python3 /measure/vm.py "$scheme" /out &
  started+=($!)
done
for one in "${started[@]}"; do
  wait "$one"
done
python3 -I "$here/report.py" "$out"
