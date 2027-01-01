# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# What the look ctwm is measured with: QEMU and NetBSD's live image, as the
# configuration NetBSD gives its ctwm is in no package of any Linux. See
# docs/looks/ctwm-look.md, "Measuring again".
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      curl python3 qemu-system-x86 ipxe-qemu seabios \
    && rm -rf /var/lib/apt/lists/*

ARG NETBSD=11.1
# The checksum is that of NetBSD's file SHA512 of this release.
COPY SHA512 vm.py /netbsd/
WORKDIR /netbsd
RUN curl -sSf --retry 3 -o live.img.gz \
      "https://cdn.netbsd.org/pub/NetBSD/images/$NETBSD/NetBSD-$NETBSD-amd64-live.img.gz" \
  && sed -E 's/SHA512 \(.*\) = (.*)/\1  live.img.gz/' SHA512 | sha512sum -c --quiet \
  && python3 vm.py prepare live.img.gz netbsd.img \
  && rm live.img.gz
