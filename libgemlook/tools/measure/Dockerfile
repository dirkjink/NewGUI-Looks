# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# EmuTOS, the free rebuild of the system of the Atari ST, in the emulator Hatari,
# to measure the look with run.sh (docs/looks/gem-look.md, "Measuring again").
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      hatari xvfb xdotool imagemagick 7zip python3 \
      gcc-m68k-linux-gnu binutils-m68k-linux-gnu \
    && rm -rf /var/lib/apt/lists/*

# The version for a ROM of 192 KB, which has the flat controls of the ST; the
# larger ones have those with edges of the later Falcon
ARG EMUTOS_VERSION=1.4
ARG EMUTOS_SUM=59abac06a2d29b0864c5a7cfb2af65f022c337aed34188e174a9a08cc737e4bc
ADD --checksum=sha256:${EMUTOS_SUM} \
    https://downloads.sourceforge.net/project/emutos/emutos/${EMUTOS_VERSION}/emutos-192k-${EMUTOS_VERSION}.zip \
    /tmp/emutos.zip
RUN mkdir /tmp/emutos && cd /tmp/emutos \
    && 7z x -bso0 /tmp/emutos.zip \
    && install -m 644 "$(find . -name etos192us.img)" /opt/emutos.img \
    && rm -r /tmp/emutos /tmp/emutos.zip
