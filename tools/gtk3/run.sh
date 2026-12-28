#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures themes of GTK 3 in the container image "gtk3-measure" (Dockerfile):
# controls, menus and the window frame, all at once.
# Usage: run.sh <directory for the results> <theme[:dark]>=<icon theme>...
set -euo pipefail

usage='usage: run.sh <directory for the results> <theme[:dark]>=<icon theme>...'
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?$usage}"
out=$(cd "$1" && pwd)
shift
: "${1:?$usage}"

pids=()
for given in "$@"; do
  theme=${given%%=*}
  for program in measure screen; do
    docker run --rm --network none -v "$here:/measure:ro" -v "$out:/out" \
      gtk3-measure timeout 100 dbus-run-session -- \
      xvfb-run -a -s "-screen 0 1600x1600x24 +extension GLX" \
      python3 -I "/measure/$program.py" "$theme" /out "${given#*=}" \
      > "$out/$program-$theme.txt" &
    pids+=("$!")
  done
done
for pid in "${pids[@]}"; do wait "$pid"; done
