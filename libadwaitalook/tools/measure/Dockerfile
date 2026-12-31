# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# GTK 4 and libadwaita in a fixed version of Fedora, to measure the theme with
# measure.py (docs/looks/adwaita-look.md, "Measuring again").
# From Docker Hub: Dependabot may not ask Fedora's own registry.
FROM docker.io/library/fedora:43@sha256:f01112b9a1f1d0504ad962d9adfa401425033f8ab067e0a821904ebdde5b8ca5

RUN dnf -y install --setopt=install_weak_deps=False \
      gtk4 libadwaita adwaita-icon-theme adwaita-sans-fonts mesa-dri-drivers \
      python3-gobject python3-pillow dbus-daemon xorg-x11-server-Xvfb \
      /usr/lib64/girepository-1.0/cairo-1.0.typelib \
    && dnf clean all

# The user whose files the measurements become
ARG UID=1000
RUN useradd -u "$UID" measure && install -d -m 700 -o measure /run/measure
USER measure
ENV XDG_RUNTIME_DIR=/run/measure GSK_RENDERER=cairo GDK_BACKEND=x11 GTK_A11Y=none
