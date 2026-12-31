# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# What the look fvwm is measured with: QEMU and the files of OpenBSD, whose
# own fvwm is no package of any Linux. run.sh installs them into a virtual
# machine. See docs/looks/fvwm-look.md, "Measuring again".
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd

# The packages of a fixed day
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      curl python3 qemu-system-x86 qemu-utils ipxe-qemu seabios \
    && rm -rf /var/lib/apt/lists/*

ARG OPENBSD=8.0
# The checksums are those of OpenBSD's file SHA256 of this release.
COPY SHA256 /openbsd/
WORKDIR /openbsd
RUN sed -E 's/.*\((.*)\).*/\1/' SHA256 \
    | xargs -P 4 -I{} curl -sSf --retry 3 -O \
      "https://cdn.openbsd.org/pub/OpenBSD/$OPENBSD/amd64/{}" \
  && sed -E 's/SHA256 \((.*)\) = (.*)/\2  \1/' SHA256 | sha256sum -c --quiet
