# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# A machine for 9front, to measure the look with run.sh
# (docs/looks/plan9-look.md, "Measuring again").
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      7zip python3 python3-pil qemu-system-x86 seabios \
    && rm -rf /var/lib/apt/lists/*

# The system, and its kernel beside it, which the machine starts
ADD --checksum=sha256:59ba79f1304f02c1aae573b337fa2569fc78027ce8e4c2056c4117e971025b91 \
    https://iso.only9fans.com/release/9front-11952.amd64.iso.gz /plan9/
RUN cd /plan9 && gunzip 9front-*.iso.gz && mv 9front-*.iso 9front.iso \
    && 7z e -bso0 9front.iso amd64/9pc64 && chmod -R a+rX /plan9
