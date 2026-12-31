# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# GTK 2.12 with Ubuntu's theme Human of Ubuntu 8.04 on an X server without a
# screen, to measure the look with run.sh (docs/looks/human-look.md, "Measuring
# again"). The packages come from Ubuntu's archive of old releases, which does
# not change any more; SHA256 has the checksum of each.
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd AS packages

COPY SHA256 /
RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends ca-certificates curl \
    && mkdir /deb /system && cd /deb \
    && cut -d ' ' -f 3 /SHA256 | xargs -P 6 -I '{}' \
      curl -fsS --retry 3 --create-dirs -o '{}' \
      "https://old-releases.ubuntu.com/ubuntu/{}" \
    && sha256sum --check --strict --quiet /SHA256 \
    && mkdir -m 1777 /system/tmp \
    && find /deb -name '*.deb' -exec dpkg-deb --extract '{}' /system ';' \
    && chmod -R u+rwX /system

FROM scratch
COPY --from=packages /system /
# what the packages do when they are installed: the lists of libraries, of the
# modules of GTK and Pango, and of fonts, and the modules of Python
RUN ["/bin/bash", "-c", "set -e; /sbin/ldconfig; mkdir -p /etc/pango; /usr/lib/libgtk2.0-0/gtk-query-immodules-2.0 > /etc/gtk-2.0/gtk.immodules; /usr/lib/libgtk2.0-0/gdk-pixbuf-query-loaders > /etc/gtk-2.0/gdk-pixbuf.loaders; for each in gobject gtk2; do cp -r /usr/share/python-support/python-$each/. /usr/lib/python-support/python-$each/python2.5/. /usr/lib/python2.5/site-packages/; done; cp -r /usr/share/pyshared/. /usr/lib/python2.5/site-packages/; cp /etc/X11/fonts/misc/xfonts-base.alias /usr/share/fonts/X11/misc/fonts.alias; mkfontdir /usr/share/fonts/X11/misc; mkdir -p -m 1777 /var/tmp; fc-cache"]
