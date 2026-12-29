# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Builds SerenityOS with the program that shows its controls (controls.cpp), and
# the emulator it is measured in (run.sh). SerenityOS has no releases: a commit
# is built, with the toolchain it brings, which loads the sources of GCC and
# Binutils and checks them. That takes 20 minutes with 20 cores.
#   docker build -t serenityos-measure libserenityoslook/tools/measure
FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd AS build
# the packages of that day; the certificates come first, as the snapshots are
# read over HTTPS
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      bison build-essential bzip2 ccache cmake curl e2fsprogs file flex \
      genext2fs git libgmp-dev libmpc-dev libmpfr-dev libssl-dev ninja-build \
      patch python3 qemu-utils rsync sudo texinfo unzip xz-utils zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*
ARG COMMIT=6a3a84a2a3e28f4b0f8f1a78a4b0de9fadeddb01
RUN useradd --create-home builder && install -d -o builder /serenity
USER builder
RUN git init --quiet /serenity && cd /serenity \
    && git fetch --quiet --depth 1 \
      https://github.com/SerenityOS/serenity.git "$COMMIT" \
    && git checkout --quiet FETCH_HEAD
COPY --chown=builder controls.cpp CMakeLists.txt /serenity/Userland/Demos/Controls/
COPY build.sh /
RUN bash /build.sh
COPY images.sh /
USER root
RUN bash /images.sh

FROM docker.io/library/ubuntu:26.04@sha256:a8417def3fc37c2d8cf513fe69ef871d415a45a27847779fae461c5047710edd
ARG SNAPSHOT=20261228T000000Z
RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates \
    && apt-get update --snapshot "$SNAPSHOT" \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      --no-install-recommends --snapshot "$SNAPSHOT" \
      python3 python3-pil qemu-system-x86 seabios \
    && rm -rf /var/lib/apt/lists/*
COPY --from=build /images /images
