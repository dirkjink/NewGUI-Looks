# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# RISC OS 5 in the emulator RPCEmu, to measure the look with run.sh
# (docs/looks/risc-os-look.md, "Measuring again").
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      g++ make qtbase5-dev qtmultimedia5-dev xvfb xdotool imagemagick \
      python3 python3-pil \
    && rm -rf /var/lib/apt/lists/*

# The emulator, whose author gives out its source; it is older than the C
# standard the compiler takes by default
ADD --checksum=sha256:4e4624641cd1a83af275bd6da8765d4a0e5e0c83f008f059014cc24c5c33d59e \
    https://www.marutan.net/rpcemu/cgi/download.php?sFName=0.9.5/rpcemu-0.9.5.tar.gz \
    /tmp/rpcemu.tar.gz
RUN mkdir /opt/rpcemu \
    && tar -xzf /tmp/rpcemu.tar.gz -C /opt/rpcemu --strip-components=1 \
    && rm /tmp/rpcemu.tar.gz \
    && cd /opt/rpcemu/src/qt5 \
    && sed -i 's/CONFIG += debug_and_release/CONFIG += debug_and_release dynarec/' \
      rpcemu.pro \
    && qmake "QMAKE_CFLAGS+=-std=gnu17 -w" "QMAKE_CXXFLAGS+=-w" \
    && make -j"$(nproc)" release

# RISC OS 5.30 for the Risc PC and its disc, under the Apache License 2.0, from
# RISC OS Open
ADD --checksum=sha256:69defdaa0429c0cb22432eb5df648cde51a73b1810cf77e6ccaded2418853dfa \
    https://www.riscosopen.org/zipfiles/platform/riscpc/IOMD-Soft.5.30.zip /tmp/rom.zip
ADD --checksum=sha256:2d0ae90df9412622950b05d1b95dbb07ed95c144213e7d677401a75c330c570e \
    https://www.riscosopen.org/zipfiles/platform/common/HardDisc4.5.30.zip /tmp/disc.zip
COPY unpack.py controls.bas /src/
RUN python3 -I /src/unpack.py /tmp/rom.zip 'soft/!Boot/Resources/SoftLoad/' /tmp/rom \
    && rm -rf /opt/rpcemu/hostfs /opt/rpcemu/roms/* \
    && python3 -I /src/unpack.py /tmp/disc.zip HardDisc4/ /opt/rpcemu/hostfs \
    && mv /tmp/rom/riscos* /opt/rpcemu/roms/riscos \
    && rm -r /tmp/rom /tmp/rom.zip /tmp/disc.zip \
    && chmod -R a+rX /opt/rpcemu
