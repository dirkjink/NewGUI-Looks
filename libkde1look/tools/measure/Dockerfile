# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# KDE 1.1 of Red Hat Linux 6.2 on an X server without a screen, and the compiler
# of that time, to measure the look with run.sh (docs/looks/kde1-look.md,
# "Measuring again"). The packages come from Red Hat's archive, which does not
# change any more; SHA256 has the checksum of each.
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd AS packages

COPY SHA256 /
RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends ca-certificates cpio curl rpm2cpio \
    && mkdir /rpm /system && cd /rpm \
    && cut -d ' ' -f 3 /SHA256 | xargs -P 6 -I '{}' \
      curl -fsS --retry 3 -O \
      "https://legacy.redhat.com/pub/redhat/linux/6.2/en/os/i386/RedHat/RPMS/{}" \
    && sha256sum --check --strict --quiet /SHA256 \
    && mkdir -m 1777 /system/tmp && cd /system \
    && for package in /rpm/*.rpm; do \
      rpm2cpio "$package" | cpio -idm --quiet || exit 1; done \
    && chmod -R u+rwX /system

FROM scratch
COPY --from=packages /system /
# what the packages do when they are installed: the list of libraries, first
# without a shell, which needs them itself
RUN ["/sbin/ldconfig", "/lib", "/usr/lib", "/usr/X11R6/lib"]
RUN ["/bin/bash", "-c", "set -e; for d in /usr/X11R6/lib /usr/lib/qt-1.45/lib; do echo $d; done > /etc/ld.so.conf; /sbin/ldconfig"]
