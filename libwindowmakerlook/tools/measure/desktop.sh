#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts an X server and Window Maker and has controls.c
# take the pictures.
# Usage: desktop.sh <default|green|pale>: the title bar in Debian's color, or
# in another
# bash 2.05 knows no pipefail
set -eu

export HOME=/tmp/home DISPLAY=:7 LANG=C PATH=$PATH:/usr/X11R6/bin
defaults=$HOME/GNUstep/Defaults
mkdir -p "$defaults" /tmp/.X11-unix
cat > "$HOME/.fonts.conf" << END
<fontconfig><match target="font">
<edit name="antialias"><bool>false</bool></edit>
</match></fontconfig>
END
# Window Maker asks who starts it
echo "user:x:$(id -u):$(id -g):User:$HOME:/bin/bash" > /etc/passwd
cp /etc/GNUstep/Defaults/* "$defaults/"
sed -i -e 's/WorkspaceBack = .*/WorkspaceBack = (solid, "#505078");/' \
  -e 's/DisableDock = NO/DisableDock = YES/' \
  -e 's/DisableClip = NO/DisableClip = YES/' \
  -e 's/-\*-helvetica-\(bold\|medium\)-.*"/Bitstream Vera Sans:\1:pixelsize=12"/' \
  -e 's/Sans:medium/Sans/' "$defaults/WindowMaker"

gcc-3.3 -O -Wall -I/usr/include/freetype2 -I/usr/X11R6/include \
  -o /tmp/controls /measure/controls.c -L/usr/X11R6/lib -lWINGs -lWUtil \
  -lwraster -lXft -lXtst -lXext -lX11 -lm

case ${1:-default} in
  green) title='(dgradient, "rgb:2e/5c/04", "rgb:4e/9a/06")' ;;
  pale) title='(solid, "rgb:c6/b9/ae")' ;;
  *) title= ;;
esac
[[ -z $title ]] || sed -i "s|FTitleBack = .*|FTitleBack = $title;|" \
  "$defaults/WindowMaker"

Xvfb "$DISPLAY" -screen 0 1000x740x24 > /tmp/xvfb.log 2>&1 &
for ((i = 0; i < 50; i++)); do
  [[ -S /tmp/.X11-unix/X7 ]] && break
  sleep 0.1
done
sleep 0.5
/usr/lib/WindowMaker/WindowMaker > /tmp/wmaker.log 2>&1 || true &
sleep 2

if ! /tmp/controls /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
[[ -z ${VERBOSE:-} ]] || tail -n 20 /tmp/*.log
