# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# The controls and window frames of Windows in its classic style, as Wine draws
# them, to measure the look with run.sh (docs/looks/windows-classic-look.md,
# "Measuring again").
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      wine wine64 fonts-wine gcc-mingw-w64-x86-64-win32 xvfb xdotool \
      imagemagick \
    && rm -rf /var/lib/apt/lists/*

COPY controls.c /src/
RUN x86_64-w64-mingw32-gcc -O1 -Wall -Wextra -Werror -mwindows /src/controls.c \
      -o /src/controls.exe -lcomctl32 -lgdi32

# The user whose files the measurements become
ARG UID=1000
RUN userdel -r ubuntu; useradd -u "$UID" -m measure
USER measure
ENV LC_ALL=C.UTF-8 LANG=C.UTF-8
# Wine's files, made once: without a theme, which leaves the classic style
ENV WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
RUN wineboot --init \
    && wine reg add 'HKCU\Software\Microsoft\Windows\CurrentVersion\ThemeManager' \
      /v ThemeActive /t REG_SZ /d 0 /f \
    && /usr/lib/x86_64-linux-gnu/wine/wineserver --wait
