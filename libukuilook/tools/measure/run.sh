#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Measures UKUI, light and dark at once, in the container image "ukui-measure"
# (Dockerfile): the controls, the switches, and a window on a screen of its own.
# The compositor needs a render node (/dev/dri/renderD128) for the round corners
# and the shadow of windows; without one these pictures are left out.
# Usage: run.sh <directory for the results> [accent as #rrggbb]
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?usage: run.sh <directory for the results> [accent]}"
out=$(cd "$1" && pwd)
accent=${2:-}
node=/dev/dri/renderD128

# A container for each picture: the compositor ends with its first client.
contain() { # <light|dark> <docker options> -- <command>
  local variant=$1 options=()
  shift
  while [[ $1 != -- ]]; do
    options+=("$1")
    shift
  done
  shift
  docker run --rm --network none -v "$here:/measure:ro" -v "$out:/out" \
    "${options[@]}" ukui-measure timeout 60 dbus-run-session -- \
    bash /measure/settings.sh "$variant" "$accent" "$@"
}

pids=()
for variant in light dark; do
  contain "$variant" -e QT_QPA_PLATFORM=offscreen -- \
    ukui-measure "$variant" /out > "$out/$variant.txt" &
  pids+=("$!")
  contain "$variant" -e QT_QPA_PLATFORM=offscreen \
    -e QT_QUICK_BACKEND=software -- \
    /usr/lib/qt6/bin/qml /measure/switch.qml -- "$variant" &
  pids+=("$!")
  for button in 607:minimize 639:maximize 671:close; do
    contain "$variant" -- bash /measure/hover.sh "$variant" "${button#*:}" \
      "${button%:*}" &
    pids+=("$!")
  done
  if [[ -e $node ]]; then
    for what in window inactive; do
      contain "$variant" --device "$node" \
        --group-add "$(stat -c %g "$node")" -- \
        bash /measure/window.sh "$variant" "$what" &
      pids+=("$!")
    done
  fi
done
for pid in "${pids[@]}"; do wait "$pid"; done
