# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# KDE 2.2 of Debian 3.0 on an X server without a screen, and the compiler of
# that time, to measure the look with run.sh (docs/looks/kde2-look.md,
# "Measuring again"). The archive the packages come from does not change any
# more. The image is for 32-bit processors.
FROM --platform=linux/386 docker.io/debian/eol:woody@sha256:a196c9897d10409c0616491ed0e5f1282d9fa708fddd53422c7b554f9003c528

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive DEBIAN_PRIORITY=critical \
      apt-get install -y \
      kdebase kdelibs3 kdelibs-dev libqt-dev g++ xvfb xbase-clients \
      xfonts-base xfonts-75dpi xfonts-100dpi < /dev/null
