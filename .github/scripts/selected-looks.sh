#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
# Builds what the developer of an application needs who links a few looks:
# - NewGUI without its test kit and without Skia, installed;
# - the workspace with NEWGUI_LOOKS, against that installation, without tests,
#   test libraries and plugins, installed;
# - an application that links the looks (.github/selected-looks), and runs it.
# Then it checks that nothing but the chosen looks was installed, and that an
# unknown look stops the configuration.
#
# This is the only build with these switches off. It needs neither vcpkg nor
# the presets, only CMake, Ninja and a compiler.
#
# Usage: .github/scripts/selected-looks.sh <build root> [static|shared]

set -euo pipefail

if [ $# -lt 1 ] || [ $# -gt 2 ]; then
  echo "usage: $0 <build root> [static|shared]" >&2
  exit 2
fi
libraries=${2:-static}
case "$libraries" in
  static) shared=OFF ;;
  shared) shared=ON ;;
  *) echo "usage: $0 <build root> [static|shared]" >&2; exit 2 ;;
esac
trees=$1/$libraries
prefix=$trees/prefix
if [ -e "$prefix" ]; then
  echo "error: $prefix exists; files of an earlier run would hide what is missing" >&2
  exit 1
fi
args=(-G Ninja -DCMAKE_BUILD_TYPE=Release "-DBUILD_SHARED_LIBS=$shared" "-DCMAKE_PREFIX_PATH=$prefix")
looks=(-DNEWGUI_LOOKS_INSTALLED_NEWGUI=ON -DNEWGUI_LOOKS_BUILD_PLUGINS=OFF
  -DBUILD_TESTING=OFF -DLIBLOOKCOMMON_BUILD_TEST_LIBRARIES=OFF)

cmake -S external/NewGUI/libngui -B "$trees/newgui" "${args[@]}" -DLIBNGUI_BUILD_TESTS=OFF
cmake --build "$trees/newgui"
cmake --install "$trees/newgui" --prefix "$prefix" >/dev/null

# ctwm has the controls of Athena, which the workspace adds by itself.
cmake -S . -B "$trees/looks" "${args[@]}" "${looks[@]}" "-DNEWGUI_LOOKS=fluxbox;ctwm"
cmake --build "$trees/looks"
cmake --install "$trees/looks" --prefix "$prefix" >/dev/null

installed=$(cd "$prefix" && find . -path '*/cmake/lib*look*' -name '*-config.cmake' -printf '%f\n' | LC_ALL=C sort | tr '\n' ' ')
expected="libathenalook-config.cmake libctwmlook-config.cmake libfluxboxlook-config.cmake liblookcommon-config.cmake "
if [ "$installed" != "$expected" ]; then
  echo "error: installed are $installed, expected were $expected" >&2
  exit 1
fi
unwanted=$(find "$prefix" -name 'ngui-look-*' -o -name 'liblookcommon_*')
if [ -n "$unwanted" ]; then
  echo "error: plugins or test libraries were installed: $unwanted" >&2
  exit 1
fi

cmake -S .github/selected-looks -B "$trees/app" "${args[@]}"
cmake --build "$trees/app"
"$trees/app/selected-looks"

if output=$(cmake -S . -B "$trees/unknown" "${args[@]}" "${looks[@]}" -DNEWGUI_LOOKS=fluxbix 2>&1); then
  echo "error: an unknown look was accepted" >&2
  exit 1
fi
if ! grep -q 'there is no look "fluxbix"' <<<"$output"; then
  echo "error: an unknown look stopped the configuration with another message: $output" >&2
  exit 1
fi
echo "selected looks: ok ($libraries)"
