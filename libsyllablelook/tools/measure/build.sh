#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Builds the program that shows Syllable's controls, and CDs that start it, in
# /images. Runs while the container image is made (Dockerfile).
set -euo pipefail

development=/syllable/dev/development
libraries=/syllable/cd/system/libraries
gcc=$development/resources/gcc/4.1.2/include/c++/4.1.2
compiler=g++-13

# The headers are those of GCC 4.1, whose names for two of its own templates
# newer compilers keep for themselves
"$compiler" -m32 -march=i586 -std=gnu++98 -O1 -fpermissive -w \
  -D__is_pod=__was_pod -D__is_empty=__was_empty \
  -U__DBL_DENORM_MIN__ -D__DBL_DENORM_MIN__=4.9406564584124654e-324 \
  -fno-pic -fno-pie -fno-stack-protector -fcf-protection=none \
  -fno-threadsafe-statics -fno-exceptions -fno-asynchronous-unwind-tables \
  -nostdinc -isystem "$gcc" -isystem "$(echo "$gcc"/i?86*)" \
  -isystem "$development/resources/glibc/2.7/include" \
  -isystem "$development/headers" \
  -isystem "$("$compiler" -print-file-name=include)" \
  -c /src/controls.cpp -o /tmp/controls.o
as --32 /src/start.s -o /tmp/start.o
# Syllable's programs are shared objects at a fixed place
ld -m elf_i386 -shared -Bsymbolic -e _start -Ttext-segment=0x80000000 \
  --hash-style=sysv -z norelro -z noseparate-code -z notext \
  -o /tmp/controls /tmp/start.o /tmp/controls.o --no-as-needed \
  "$libraries"/{libsyllable.so.7,libstdc++.so.6,libm.so.2,libgcc_s.so.3,libc.so.2}

mkdir -p /images
{
  printf 'default 0\ntimeout 0\n'
  cat /syllable/cd/menu.lst
} > /tmp/menu.lst
for scene in "controls own" "frames own" "sizes own" "controls marked" \
  "frames marked"; do
  read -r mode colors <<< "$scene"
  # it starts the program instead of the one that installs Syllable
  sed '/^aterm/d' /syllable/cd/system/init.sh > /tmp/init.sh
  echo "/system/bin/controls $mode > /dev/null 2>&1 &" >> /tmp/init.sh
  sed 's/=  640  480/= 1024  768/; s/RGB16/RGB32/' \
    /syllable/cd/system/config/appserver > /tmp/appserver
  if [ "$colors" = marked ]; then
    python3 -I /src/colors.py /tmp/appserver
  fi
  xorriso -indev /syllable/cd.iso -outdev "/images/$mode-$colors.iso" \
    -boot_image any replay -map /tmp/menu.lst /boot/grub/menu.lst \
    -map /tmp/init.sh /system/init.sh \
    -map /tmp/appserver /system/config/appserver \
    -map /tmp/controls /system/bin/controls \
    -chmod 0755 /system/bin/controls /system/init.sh -- \
    -rm_r /Packages -- > /tmp/log 2>&1 || {
    tail -20 /tmp/log
    exit 1
  }
done
chmod -R a+rX /images
