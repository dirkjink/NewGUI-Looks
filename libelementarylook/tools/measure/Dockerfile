# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# GTK 4 with the stylesheet of elementary OS in a fixed version of Fedora, to
# measure the theme with measure.py (docs/looks/elementary-look.md, "Measuring
# again"). No distribution but elementary OS has the stylesheet as a package, so
# it is built from a fixed commit of its repository.
# From Docker Hub: Dependabot may not ask Fedora's own registry.
FROM docker.io/library/fedora:43@sha256:f01112b9a1f1d0504ad962d9adfa401425033f8ab067e0a821904ebdde5b8ca5

RUN dnf -y install --setopt=install_weak_deps=False \
      gtk4 granite-7 elementary-icon-theme rsms-inter-fonts rsms-inter-vf-fonts \
      mesa-dri-drivers python3-gobject python3-pillow dbus-daemon \
      xorg-x11-server-Xvfb /usr/lib64/girepository-1.0/cairo-1.0.typelib \
      git-core meson sassc gettext appstream \
    && dnf clean all

# version 8.2.2
ARG STYLESHEET=9cfb767873d583f6ed29e96cf27728bb69fd9237
RUN git init -q /tmp/stylesheet && cd /tmp/stylesheet \
    && git fetch -q --depth 1 https://github.com/elementary/stylesheet.git "$STYLESHEET" \
    && git checkout -q FETCH_HEAD \
    && meson setup build --prefix=/usr && meson install -C build \
    && rm -rf /tmp/stylesheet

# The user whose files the measurements become
ARG UID=1000
RUN useradd -u "$UID" measure && install -d -m 700 -o measure /run/measure
USER measure
ENV XDG_RUNTIME_DIR=/run/measure GSK_RENDERER=cairo GDK_BACKEND=x11 GTK_A11Y=none
