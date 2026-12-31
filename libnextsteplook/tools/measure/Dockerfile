# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# GNUstep and Window Maker, as Ubuntu 26.04 has them, to measure the look
# NeXTSTEP with run.sh (docs/looks/nextstep-look.md, "Measuring again").
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      libgnustep-gui-dev gnustep-gui-runtime gnustep-back0.32-cairo gobjc \
      gnustep-make make wmaker xterm xvfb xdotool x11-apps imagemagick \
      fonts-noto-core \
    && rm -rf /var/lib/apt/lists/*

COPY controls.m /src/
RUN cd /src && . /usr/share/GNUstep/Makefiles/GNUstep.sh \
    && gcc $(gnustep-config --objc-flags) -std=gnu11 -Wall controls.m \
      -o /usr/local/bin/gnustep-controls $(gnustep-config --gui-libs)

# The user whose files the measurements become
ARG UID=1000
RUN userdel -r ubuntu; useradd -u "$UID" -m measure
USER measure
ENV LC_ALL=C.UTF-8 LANG=C.UTF-8
