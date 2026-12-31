# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# A machine for OS/2 Warp 4 and a program that shows its controls, to measure the
# look with run.sh (docs/looks/os2-warp-look.md, "Measuring again"). It contains
# nothing of OS/2: run.sh gets the disk of an installed one.
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      qemu-system-x86 qemu-utils seabios mtools python3 python3-pil unzip \
    && rm -rf /var/lib/apt/lists/*

# The compiler for OS/2, an archive that also unpacks itself; it reports
# leading bytes, which is no error (unzip's status 1)
ADD --checksum=sha256:edfa16747c02fa962dca1489dde2233257c93182b46dc1dbf42a6ea1492f74ad \
    https://github.com/open-watcom/open-watcom-v2/releases/download/2026-12-05-Build/open-watcom-2_0-c-linux-x64 \
    /tmp/watcom.zip
RUN mkdir /opt/watcom && cd /opt/watcom \
    && { unzip -q /tmp/watcom.zip 'binl64/*' 'h/*' 'lib286/*' 'lib386/*' \
      || [ $? -eq 1 ]; } \
    && chmod -R a+rX /opt/watcom && chmod a+x /opt/watcom/binl64/* \
    && rm /tmp/watcom.zip

COPY controls.c /src/
ENV WATCOM=/opt/watcom INCLUDE=/opt/watcom/h:/opt/watcom/h/os2
RUN cd /src && PATH="/opt/watcom/binl64:$PATH" \
      owcc -b os2v2_pm -std=c99 -Wall -Wextra -Werror -o controls.exe controls.c
