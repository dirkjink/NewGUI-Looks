# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# A machine for Syllable Desktop 0.6.7 and a program that shows its controls, to
# measure the look with run.sh (docs/looks/syllable-look.md, "Measuring again").
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      qemu-system-x86 qemu-utils seabios xorriso 7zip unzip xz-utils g++-13 \
      binutils python3 python3-pil \
    && rm -rf /var/lib/apt/lists/*

# Syllable's CD and what one builds its programs with
ARG SYLLABLE=https://downloads.sourceforge.net/project/syllable/Syllable/0.6.7
ADD --checksum=sha256:6599c235ba7242bc58b2dabc69559b25c183e32629b4af2b03be7be355e45fca \
    $SYLLABLE/SyllableDesktop-0.6.7-1.i586.iso.7z /downloads/cd.7z
ADD --checksum=sha256:4963f667d13b0f2addaaaac0a1cd11e965fe79667555af6d03db453f3ace3623 \
    $SYLLABLE/SyllableDesktop-0.6.7-development-1.i586.zip /downloads/dev.zip
RUN mkdir -p /syllable/dev /syllable/cd && cd /syllable \
    && 7z e -so /downloads/cd.7z SyllableDesktop/SyllableDesktop-0.6.7.i586.iso \
      > cd.iso \
    && unzip -p /downloads/dev.zip '*.i586.zip.xz' | xz -dc > dev.zip \
    && unzip -q dev.zip -d dev \
    && xorriso -osirrox on -indev cd.iso -extract /system cd/system \
      -extract /boot/grub/menu.lst cd/menu.lst > /dev/null 2>&1 \
    && chmod -R u+w cd && rm -r dev.zip /downloads

COPY build.sh colors.py controls.cpp start.s /src/
RUN bash /src/build.sh && rm -r /syllable
