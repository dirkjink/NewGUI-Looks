# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# AROS, the free rebuild of AmigaOS 3.1, in the emulator FS-UAE, to measure the
# look with run.sh (docs/looks/workbench-look.md, "Measuring again").
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      fs-uae xvfb xdotool imagemagick 7zip \
      libgl1 libgl1-mesa-dri libglx-mesa0 python3 \
    && rm -rf /var/lib/apt/lists/*

# The build of one night for computers with a 68000 processor, under the AROS
# Public License. The project removes such builds after a while: for a later one
# give its date and sum (--build-arg) and compare what run.sh prints.
ARG AROS_DATE=20261228
ARG AROS_SUM=70daf1ddd74b782b3bb467376f6bf830e6e107122eda9994efd88b64fc9e0362
ADD --checksum=sha256:${AROS_SUM} \
    https://downloads.sourceforge.net/project/aros/nightly2/${AROS_DATE}/Binaries/AROS-${AROS_DATE}-amiga-m68k-boot-iso.zip \
    /tmp/aros.zip
RUN mkdir /tmp/aros && cd /tmp/aros \
    && 7z x -bso0 /tmp/aros.zip \
    && 7z x -bso0 -o/opt/aros "$(find . -name '*.iso')" \
    && rm -r /tmp/aros /tmp/aros.zip \
    && chmod -R a+rX /opt/aros
