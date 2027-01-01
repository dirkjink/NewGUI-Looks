# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Oroborus 2.0.13 of Debian 3.1 on an X server without a screen, to measure the
# look with run.sh (docs/looks/oroborus-look.md, "Measuring again"). The
# packages come from Debian's archive, which does not change any more; SHA256 has
# the checksum of each.
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd AS packages

COPY SHA256 /
RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends ca-certificates curl \
    && mkdir /deb /system && cd /deb \
    && cut -d ' ' -f 3 /SHA256 | xargs -P 6 -I '{}' \
      curl -fsS --retry 3 --create-dirs -o '{}' \
      "https://archive.debian.org/debian/{}" \
    && sha256sum --check --strict --quiet /SHA256 \
    && mkdir -m 1777 /system/tmp \
    && find /deb -name '*.deb' -exec dpkg-deb --extract '{}' /system ';' \
    && chmod -R u+rwX /system

FROM scratch
COPY --from=packages /system /
# what the packages do when they are installed: the lists of libraries, of the
# modules of GTK and Pango, and of fonts; and the names others know files by
RUN ["/bin/bash", "-c", "set -e; echo /usr/X11R6/lib >> /etc/ld.so.conf; /sbin/ldconfig; mkdir -p /etc/pango; gtk-query-immodules-2.0 > /etc/gtk-2.0/gtk.immodules; gdk-pixbuf-query-loaders > /etc/gtk-2.0/gdk-pixbuf.loaders; pango-querymodules > /etc/pango/pango.modules; cp /etc/X11/fonts/misc/xfonts-base.alias /usr/X11R6/lib/X11/fonts/misc/fonts.alias; cp /usr/lib/python2.3/site-packages/pygtk.py.python2.3-gtk2 /usr/lib/python2.3/site-packages/pygtk.py; /usr/X11R6/bin/mkfontdir /usr/X11R6/lib/X11/fonts/misc; /usr/X11R6/bin/mkfontdir /usr/X11R6/lib/X11/fonts/75dpi; fc-cache"]
