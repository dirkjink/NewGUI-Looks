#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the window frames of NetBSD's ctwm in a virtual machine, in the
# container image "ctwm-measure" (Dockerfile), in less than a minute. Needs
# /dev/kvm.
# Usage: run.sh <directory for the results>, which gets the pictures; prints the
# colors in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results>}"
out=$(cd "$1" && pwd)

docker run --rm --network none --device /dev/kvm --user "$(id -u):$(id -g)" \
  --group-add "$(stat -c %g /dev/kvm)" -v "$here:/measure:ro" \
  -v "$out:/results" ctwm-measure \
  python3 -u /measure/vm.py measure /netbsd/netbsd.img /measure /results \
  > "$out/console.txt" 2>&1
python3 -I "$here/report.py" "$out/out"
