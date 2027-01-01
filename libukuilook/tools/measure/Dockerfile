# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# UKUI's Qt 6 theme and its compositor, as Ubuntu 26.04 has them, to measure the
# look with run.sh (docs/looks/ukui-look.md, "Measuring again").
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      g++ cmake ninja-build qt6-base-dev qt6-ukui-platformtheme ukui-themes \
      hicolor-icon-theme qt6-svg-plugins librsvg2-common libglib2.0-bin \
      fonts-noto-core dbus libgl1-mesa-dri libegl1 libgles2 xvfb \
      kylin-wayland-compositor kylin-wayland-compositor-tools qt6-wayland \
      grim sway libgbm1 qml-qt6 qml-module-org-ukui-qqc2desktopstyle-qt6 \
      qml6-module-qtquick-window qml6-module-qtquick-controls \
      qml6-module-qtquick-layouts qml6-module-qtquick-templates \
      qml6-module-qtquick-shapes qml6-module-qt5compat-graphicaleffects \
    && rm -rf /var/lib/apt/lists/*

COPY CMakeLists.txt main.cpp /src/
RUN cmake -S /src -B /build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    && cmake --build /build && cmake --install /build && rm -r /build

# The user whose files the measurements become
ARG UID=1000
RUN userdel -r ubuntu; useradd -u "$UID" -m measure \
    && install -d -m 700 -o measure /run/measure
USER measure
ENV XDG_RUNTIME_DIR=/run/measure LC_ALL=C.UTF-8 GSETTINGS_BACKEND=keyfile \
    XDG_CURRENT_DESKTOP=UKUI QT_QPA_PLATFORMTHEME=ukui
