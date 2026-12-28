#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures Deepin, light and dark at once, in the container image
# "deepin-measure" (Dockerfile): deepin-measure the controls, window.sh the
# window frame on a screen of its own.
# Usage: run.sh <directory for the results> [accent as #rrggbb]
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results> [accent]}"
out=$(cd "$1" && pwd)

# A container for each: two window managers would share one configuration.
contain() {
  docker run --rm --network none -v "$here:/measure:ro" -v "$out:/out" \
    deepin-measure timeout 60 dbus-run-session -- "$@"
}

pids=()
for variant in light dark; do
  contain env QT_QPA_PLATFORM=offscreen \
    deepin-measure "$variant" /out ${2:+"$2"} > "$out/$variant.txt" &
  pids+=("$!")
  contain bash /measure/window.sh "$variant" > "$out/window-$variant.txt" &
  pids+=("$!")
done
for pid in "${pids[@]}"; do wait "$pid"; done
