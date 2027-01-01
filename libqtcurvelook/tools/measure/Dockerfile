# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# KDE 4.8 with the style and the window decoration QtCurve on an X server without
# a screen, to measure the look with run.sh (docs/looks/qtcurve-look.md,
# "Measuring again"). The archive the packages come from does not change any
# more.
FROM docker.io/debian/eol:wheezy@sha256:bddcd5525189f4afeb098fba34e3131c1483fe7f54aebfad9befcb481bd8f9ed

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --force-yes \
      --no-install-recommends \
      kde-window-manager kde-workspace-bin kde-style-qtcurve kwin-style-qtcurve \
      python-qt4 dbus-x11 xvfb xauth ttf-dejavu-core x11-xserver-utils xdotool \
    && dbus-uuidgen --ensure && chmod a+w /etc/passwd \
    && rm -rf /var/lib/apt/lists/*
