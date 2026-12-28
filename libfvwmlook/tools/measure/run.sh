#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the window frames of OpenBSD's fvwm in a virtual machine, in the
# container image "fvwm-measure" (Dockerfile). The first run installs OpenBSD,
# which takes two minutes; later ones use the disk it left. Needs /dev/kvm.
# Usage: run.sh <directory for the results>, which gets the pictures and the
# disk; prints the colors in the pictures
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

machine() { # <arguments of vm.py>
  docker run --rm --network none --device /dev/kvm --user "$(id -u):$(id -g)" \
    --group-add "$(stat -c %g /dev/kvm)" -v "$here:/measure:ro" \
    -v "$out:/results" fvwm-measure \
    python3 -u /measure/vm.py "$@" >> "$out/console.txt" 2>&1
}

: > "$out/console.txt"
if [[ ! -e $out/openbsd.qcow2 ]]; then
  machine install /results/new.qcow2
  mv "$out/new.qcow2" "$out/openbsd.qcow2"
fi
machine measure /results/openbsd.qcow2 /measure /results
python3 -I "$here/report.py" "$out/out"
