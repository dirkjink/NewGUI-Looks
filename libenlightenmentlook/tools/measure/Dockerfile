# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Enlightenment and the toolkit it is made with, as Ubuntu 26.04 has them, to
# measure the look with run.sh (docs/looks/enlightenment-look.md, "Measuring
# again").
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      enlightenment libelementary-bin libefl-all-dev gcc libc6-dev pkg-config \
      xvfb xdotool imagemagick dbus fonts-noto-core libgl1-mesa-dri \
    && rm -rf /var/lib/apt/lists/*

COPY controls.c window.c /src/
RUN for program in controls window; do \
      gcc -O1 "/src/$program.c" -o "/usr/local/bin/efl-$program" \
        $(pkg-config --cflags --libs elementary ecore-evas) || exit 1; \
    done

# The user whose files the measurements become
ARG UID=1000
RUN userdel -r ubuntu; useradd -u "$UID" -m measure \
    && install -d -m 700 -o measure /run/measure
USER measure
ENV XDG_RUNTIME_DIR=/run/measure LC_ALL=C.UTF-8 LANG=C.UTF-8 ELM_ACCEL=none
