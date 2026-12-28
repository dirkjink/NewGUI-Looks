# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# GTK 3 with themes of its time and the window manager Marco, as Ubuntu 24.04 has
# them, to measure the looks made after these themes with run.sh. Which look
# belongs to which theme: the page of the look, "Measuring again".
FROM docker.io/library/ubuntu:24.04@sha256:541f4bc68ba6724c7bbf055e3f8e9fd1be134f690a5521a22e7904249ed82f09

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      mate-themes mate-icon-theme arc-theme materia-gtk-theme numix-gtk-theme \
      light-themes \
      clearlooks-phenix-theme \
      adwaita-icon-theme \
      marco mate-settings-daemon-common mate-desktop-common \
      gir1.2-gtk-3.0 python3-gi python3-gi-cairo python3-pil \
      libglib2.0-bin dconf-gsettings-backend dbus fonts-noto-core \
      xvfb xauth libxtst6 imagemagick libgl1-mesa-dri \
    && rm -rf /var/lib/apt/lists/*

# The user whose files the measurements become
ARG UID=1000
RUN userdel -r ubuntu; useradd -u "$UID" -m measure \
    && install -d -m 700 -o measure /run/measure
USER measure
ENV XDG_RUNTIME_DIR=/run/measure GDK_BACKEND=x11 NO_AT_BRIDGE=1 \
    LC_ALL=C.UTF-8 GSETTINGS_BACKEND=keyfile
