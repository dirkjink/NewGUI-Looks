#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures the controls, lists and window frames of OS/2 Warp 4 in the container
# image "os2-warp-measure" (Dockerfile), all at once, each in a machine of its
# own without a network.
# Usage: run.sh <disk> <directory for the results>: the disk of an installed OS/2
# (docs/looks/os2-warp-look.md, "Measuring again"), which is only read; the
# directory gets the pictures. Prints the pixels of the edges and signs in them
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
usage="usage: run.sh <disk> <directory for the results>"
disk=$(realpath -e "${1:?$usage}")
mkdir -p "${2:?$usage}"
out=$(cd "$2" && pwd)

pids=()
for what in controls lists frames; do
  docker run --rm --network none --user "$(id -u):$(id -g)" \
    --tmpfs /work:mode=1777 -v "$here:/measure:ro" -v "$disk:/disk:ro" \
    -v "$out:/out" os2-warp-measure \
    timeout 900 python3 -I /measure/measure.py "$what" &
  pids+=("$!")
done
for pid in "${pids[@]}"; do wait "$pid"; done
python3 -I "$here/report.py" "$out"
