# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# The Athena widgets of X11 and its window manager twm, as Ubuntu 26.04 has
# them, to measure the look with run.sh (docs/looks/athena-look.md, "Measuring
# again").
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      twm libxaw7-dev libxt-dev gcc libc6-dev xvfb xdotool imagemagick \
      x11-xserver-utils xfonts-base xfonts-75dpi \
    && rm -rf /var/lib/apt/lists/*

COPY controls.c /src/
RUN gcc -O1 -Wall -Wextra -Werror /src/controls.c -o /usr/local/bin/athena-controls \
      -lXaw -lXt -lX11

# The user whose files the measurements become
ARG UID=1000
RUN userdel -r ubuntu; useradd -u "$UID" -m measure
USER measure
ENV LC_ALL=C.UTF-8 LANG=C.UTF-8
