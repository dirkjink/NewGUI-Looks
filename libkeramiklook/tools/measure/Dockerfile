# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# KDE 3.5 with its style Keramik on an X server without a screen, to measure the
# look with run.sh (docs/looks/keramik-look.md, "Measuring again"). The archive
# the packages come from does not change any more.
FROM docker.io/debian/eol:lenny@sha256:c3ccfeb011d015021c84da0a502d9328dc17bdc1ca16ee503bac98a537305691

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends \
      kwin kdebase-bin kdelibs-bin python-kde3 python-qt3 xvfb xfonts-base \
      ttf-dejavu-core x11-xserver-utils \
    && rm -rf /var/lib/apt/lists/*
