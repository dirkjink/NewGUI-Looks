# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# GTK 2.4 with the theme Bluecurve of Fedora Core 3 on an X server without a
# screen, to measure the look with run.sh (docs/looks/bluecurve-look.md,
# "Measuring again"). The packages come from Fedora's archive, which does not
# change any more; SHA256 has the checksum of each.
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd AS packages

COPY SHA256 /
RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends ca-certificates cpio curl rpm2cpio \
    && mkdir /rpm /system && cd /rpm \
    && cut -d ' ' -f 3 /SHA256 | xargs -P 6 -I '{}' \
      curl -fsS --retry 3 -O \
      "https://archives.fedoraproject.org/pub/archive/fedora/linux/core/3/i386/os/Fedora/RPMS/{}" \
    && sha256sum --check --strict --quiet /SHA256 \
    && mkdir -m 1777 /system/tmp && cd /system \
    && for package in /rpm/*.rpm; do \
      rpm2cpio "$package" | cpio -idm --quiet || exit 1; done \
    && chmod -R u+rwX /system

FROM scratch
COPY --from=packages /system /
# what the packages do when they are installed: the lists of libraries, of the
# modules of GTK and Pango, and of fonts
RUN ["/bin/bash", "-c", "set -e; echo /usr/X11R6/lib >> /etc/ld.so.conf; /sbin/ldconfig; host=i386-redhat-linux-gnu; gtk-query-immodules-2.0-32 > /etc/gtk-2.0/$host/gtk.immodules; gdk-pixbuf-query-loaders-32 > /etc/gtk-2.0/$host/gdk-pixbuf.loaders; pango-querymodules-32 > /etc/pango/$host/pango.modules; /usr/X11R6/bin/mkfontdir /usr/X11R6/lib/X11/fonts/misc; fc-cache"]
