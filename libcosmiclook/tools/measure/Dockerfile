# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# libcosmic, the toolkit of the COSMIC desktop, in the revision the programs of
# COSMIC 1.11.0 are built with, to measure the theme with the program beside
# this file, and COSMIC's compositor with a program, to measure the frames of
# windows (docs/looks/cosmic-look.md, "Measuring again"). sway loses its file
# capability, which a container without that privilege refuses to run.
# From Docker Hub: Dependabot may not ask Fedora's own registry.
FROM docker.io/library/fedora:43@sha256:f01112b9a1f1d0504ad962d9adfa401425033f8ab067e0a821904ebdde5b8ca5

RUN dnf -y install --setopt=install_weak_deps=False \
      cargo rust gcc gcc-c++ git-core pkgconf-pkg-config \
      libxkbcommon-devel wayland-devel fontconfig-devel freetype-devel expat-devel \
      cosmic-icon-theme open-sans-fonts google-noto-sans-mono-vf-fonts \
      cosmic-comp cosmic-files sway foot grim \
      mesa-dri-drivers mesa-libEGL mesa-libgbm dbus-daemon \
    && dnf clean all \
    && setcap -r "$(readlink -f "$(command -v sway)")"

# The user whose files the measurements become
ARG UID=1000
RUN useradd -u "$UID" measure && install -d -o measure /build
USER measure
WORKDIR /build
COPY --chown=measure Cargo.toml Cargo.lock ./
COPY --chown=measure src src
RUN cargo build --release --locked
ENV PATH=/build/target/release:/usr/local/bin:/usr/bin
