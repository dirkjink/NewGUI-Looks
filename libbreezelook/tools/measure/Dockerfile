# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Qt 6 with KDE's styles Breeze and Oxygen and KWin in a fixed version of
# Fedora, to measure them with run.sh (docs/looks/breeze-look.md and
# docs/looks/oxygen-look.md, "Measuring again").
# From Docker Hub: Dependabot may not ask Fedora's own registry.
FROM docker.io/library/fedora:43@sha256:f01112b9a1f1d0504ad962d9adfa401425033f8ab067e0a821904ebdde5b8ca5

RUN dnf -y install --setopt=install_weak_deps=False \
      plasma-breeze-qt6 plasma-breeze-common plasma-breeze breeze-icon-theme \
      plasma-oxygen-qt6 plasma-oxygen oxygen-icon-theme \
      plasma-integration kwin google-noto-sans-vf-fonts mesa-dri-drivers \
      python3-pyside6 python3-pillow dbus-daemon \
    && dnf clean all

# The user whose files the measurements become
ARG UID=1000
RUN useradd -u "$UID" measure && install -d -m 700 -o measure /run/measure
USER measure
ENV XDG_RUNTIME_DIR=/run/measure QT_QPA_PLATFORMTHEME=kde \
    XDG_CURRENT_DESKTOP=KDE KDE_SESSION_VERSION=6
