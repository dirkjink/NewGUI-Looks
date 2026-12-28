#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Inside the container: sets the variant, the font and the accent in the
# desktop's settings and runs a command with them.
# Usage: settings.sh <light|dark> <accent or nothing> <command>
set -euo pipefail

gsettings set org.ukui.style style-name "ukui-$1"
gsettings set org.ukui.style system-font "Noto Sans"
if [[ -n $2 ]]; then
  gsettings set org.ukui.style theme-color "$2"
fi
shift 2
exec "$@"
