# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# GTK 3 and GTK 4 with Linux Mint's theme Mint-Y and its window manager Muffin
# in a fixed version of Fedora, to measure the theme with run.sh
# (docs/looks/mint-look.md, "Measuring again").
# From Docker Hub: Dependabot may not ask Fedora's own registry.
FROM docker.io/library/fedora:43@sha256:f01112b9a1f1d0504ad962d9adfa401425033f8ab067e0a821904ebdde5b8ca5

RUN dnf -y install --setopt=install_weak_deps=False \
      mint-y-theme mint-themes-gtk3 mint-themes-gtk4 mint-y-icons \
      gtk3 gtk4 muffin cinnamon-desktop cinnamon-settings-daemon google-noto-sans-vf-fonts \
      mesa-dri-drivers python3-gobject python3-pillow dbus-daemon \
      xorg-x11-server-Xvfb xwd ImageMagick \
      /usr/lib64/girepository-1.0/cairo-1.0.typelib \
    && dnf clean all

# The user whose files the measurements become
ARG UID=1000
RUN useradd -u "$UID" measure && install -d -m 700 -o measure /run/measure
USER measure
ENV XDG_RUNTIME_DIR=/run/measure GSK_RENDERER=cairo GDK_BACKEND=x11 GTK_A11Y=none \
    GSETTINGS_BACKEND=keyfile GI_TYPELIB_PATH=/usr/lib64/muffin \
    LD_LIBRARY_PATH=/usr/lib64/muffin
