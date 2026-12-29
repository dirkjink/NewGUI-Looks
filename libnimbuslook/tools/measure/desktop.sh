#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Lets Controls.java draw its pictures in run.sh's container, on a screen of its
# own: with Nimbus' colors, with a green base color and with dark ones.
# Usage: desktop.sh
set -euo pipefail

export DISPLAY=:7 HOME=/tmp
Xvfb :7 -screen 0 1080x760x24 > /dev/null 2>&1 &
sleep 1
javac -d /tmp/classes /measure/Controls.java

pids=()
# scheme <name> [<base color>=RRGGBB ...]
scheme() {
  local name=$1
  shift
  # text without gray pixels
  java -Dswing.aatext=false -cp /tmp/classes Controls /out "$name" "$@" \
    > "/out/$name.txt" &
  pids+=($!)
}
scheme default
scheme green nimbusBase=3A7A2E
scheme dark control=3C3F41 nimbusBlueGrey=5A6068 \
  nimbusLightBackground=2B2B2B text=E6E6E6 info=4B4B3A
# not for Xvfb, which does not end by itself
for pid in "${pids[@]}"; do
  wait "$pid"
done
