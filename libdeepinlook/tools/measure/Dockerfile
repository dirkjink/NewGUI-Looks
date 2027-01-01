# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Deepin's toolkit DTK 6 and its window manager, as Arch Linux packed them on a
# fixed day, to measure the look with run.sh (docs/looks/deepin-look.md,
# "Measuring again"). Deepin's own image has no tags to fix a version with.
FROM docker.io/library/archlinux:latest@sha256:ff915a70e9b20e35d4bd0b596df4d5955ad252c3df03b9fcc8f71890ea5ae334

RUN echo 'Server=https://archive.archlinux.org/repos/2026/12/27/$repo/os/$arch' \
      > /etc/pacman.d/mirrorlist \
    && pacman -Syyuu --noconfirm --needed \
      base-devel cmake ninja dtk6widget deepin-qt6integration \
      deepin-qt6platform-plugins deepin-kwin deepin-icon-theme \
      deepin-desktop-theme deepin-desktop-schemas noto-fonts \
      xorg-server-xvfb xorg-xwd xdotool imagemagick mesa dbus \
    && pacman -Scc --noconfirm

COPY CMakeLists.txt main.cpp /src/
RUN cmake -S /src -B /build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    && cmake --build /build && cmake --install /build && rm -r /build

# The user whose files the measurements become
ARG UID=1000
RUN useradd -u "$UID" -m measure && install -d -m 700 -o measure /run/measure
USER measure
ENV XDG_RUNTIME_DIR=/run/measure
