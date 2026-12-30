#!/bin/bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Runs in the container: starts an X server and Fluxbox and has controls.py take
# the pictures.
# Usage: desktop.sh <default|green|glisp>: the style Meta with the font of the
# other looks' measurements, the same with other colors, or as it is
# bash 2.05 knows no pipefail
set -eu

export HOME=/tmp/home DISPLAY=:7 LANG=C PATH=$PATH:/usr/X11R6/bin
mkdir -p "$HOME/.fluxbox" /tmp/.X11-unix
cat > "$HOME/.fonts.conf" << END
<fontconfig><match target="font">
<edit name="antialias"><bool>false</bool></edit>
</match></fontconfig>
END
cp /etc/X11/fluxbox/keys "$HOME/.fluxbox/"
cat > "$HOME/.fluxbox/menu" << END
[begin] (Fluxbox)
[exec] (Editor) {vi}
[submenu] (More)
[exec] (One) {x}
[exec] (Two) {x}
[end]
[config] (Configuration)
[separator]
[workspaces] (Workspaces)
[exit] (Exit)
[end]
END
style=/usr/share/fluxbox/styles/Meta
if [[ $1 != glisp ]]; then
  sed -e 's/^\*font:.*/*font: Bitstream Vera Sans:pixelsize=12/' "$style" \
    > /tmp/style
  style=/tmp/style
fi
if [[ $1 == green ]]; then
  sed -i -e 's/#849ec6/#8ab35c/' -e 's/#526d8c/#2e5c04/' "$style"
fi
sed -e "s|^session.styleFile:.*|session.styleFile: $style|" \
  /etc/X11/fluxbox/init > "$HOME/.fluxbox/init"
[[ $1 == glisp ]] ||
  echo "session.screen0.antialias: true" >> "$HOME/.fluxbox/init"

Xvfb "$DISPLAY" -screen 0 1000x700x24 > /tmp/xvfb.log 2>&1 &
for ((i = 0; i < 50; i++)); do
  [[ -S /tmp/.X11-unix/X7 ]] && break
  sleep 0.1
done
sleep 0.5
fluxbox > /tmp/fluxbox.log 2>&1 &
sleep 2

if ! python2.3 /measure/controls.py /out > /tmp/controls.log 2>&1; then
  tail -n 20 /tmp/*.log >&2
  exit 1
fi
[[ -z ${VERBOSE:-} ]] || tail -n 20 /tmp/*.log
