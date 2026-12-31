# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# XView, the toolkit of OPEN LOOK, and its window manager olwm, as Debian had
# them, to measure the look with run.sh (docs/looks/open-look-look.md,
# "Measuring again"). XView runs with 32 bits only: build with --platform
# linux/386.
FROM docker.io/library/debian:bullseye-slim@sha256:e5b6442dd2e9684cf5e87d8338b5968f3b348636fc0be6d7850a381e3731a2bd

# The packages of a fixed day; their signatures are checked, but not whether
# they are of today
ARG SNAPSHOT=20260824T000000Z
RUN archive=http://snapshot.debian.org/archive \
    && echo "deb $archive/debian/$SNAPSHOT bullseye main" > /etc/apt/sources.list \
    && echo "deb $archive/debian-security/$SNAPSHOT bullseye-security main" \
      >> /etc/apt/sources.list \
    && apt-get -o Acquire::Check-Valid-Until=false update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends \
      gcc libc6-dev libx11-dev libxext6 libxpm4 libncurses5 xbitmaps xvfb \
      xdotool imagemagick x11-xserver-utils xfonts-base xfonts-75dpi \
    && rm -rf /var/lib/apt/lists/*

# XView 3.2p1.4-28.2, which Debian no longer has: the libraries, their headers
# and olwm
ADD --checksum=sha256:74968b5e53c6dee5251c7e77044de688e08c16a494d6b51135b102c1feab16c6 \
    https://snapshot.debian.org/file/1abdbd05c5a21a44fe9a55114f429ed250b306c5 \
    /tmp/xviewg.deb
ADD --checksum=sha256:3edae410a073eac79f9de38430a4d3d48a4ec2f0797c8f4157691b92ef10f6de \
    https://snapshot.debian.org/file/6ea4f7a63e9058018ee6928e5b4b5b389c4f65e9 \
    /tmp/xviewg-dev.deb
ADD --checksum=sha256:b90b8d3f426b0fb23baaf1fc7d95d3b31796c01ef058bd03d038fdf6bfc8d313 \
    https://snapshot.debian.org/file/e46b67bd364421f194b14c925615911da0f1a2b2 \
    /tmp/olwm.deb
RUN dpkg -i /tmp/xviewg.deb /tmp/xviewg-dev.deb /tmp/olwm.deb && rm /tmp/*.deb

# Without warnings: the headers of XView are older than the C standard
COPY controls.c /src/
RUN gcc -w /src/controls.c -o /usr/local/bin/openlook-controls \
      -lxview -lolgx -lX11

# The user whose files the measurements become
ARG UID=1000
RUN useradd -u "$UID" -m measure
USER measure
# Keys reach all controls, a click chooses the window, and olwm does not hold
# the screen while a menu is open, or no picture could be taken
RUN printf 'OpenWindows.%s\n' 'KeyboardCommands: Full' 'SetInput: select' \
      'ServerGrabs: False' 'PopupJumpCursor: False' > ~/.Xdefaults
ENV OPENWINHOME=/usr LC_ALL=C
