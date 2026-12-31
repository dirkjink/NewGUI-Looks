# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libindustriallook/libindustriallook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libindustriallook VERSION 0.1.0
  DESCRIPTION "The look Industrial of Ximian for NewGUI"
  LANGUAGES CXX)

# Not in add_look_package(): it works only in the directory's own scope.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()

# How a look package is built and installed, its options and tests included, is
# the same for all looks (liblookcommon/cmake/liblookcommon-look-package.cmake).
if(NOT TARGET lookcommon::lookcommon)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()

add_look_package(industrial
  SOURCES
    libindustriallook/industrial_colors.cpp
    libindustriallook/industrial_control_look.cpp
    libindustriallook/industrial_control_look_containers.cpp
    libindustriallook/industrial_control_look_lists.cpp
    libindustriallook/industrial_drawing.cpp
    libindustriallook/industrial_palette.cpp
    libindustriallook/industrial_window_decorator.cpp
  PLUGIN_SOURCE libindustriallook/industrial_look_plugin.cpp
  HEADERS
    libindustriallook/industrial_look.hpp
  PRIVATE_HEADERS
    libindustriallook/private/industrial_colors.hpp
    libindustriallook/private/industrial_control_look.hpp
    libindustriallook/private/industrial_drawing.hpp
    libindustriallook/private/industrial_window_decorator.hpp
  UNIT_TESTS
    libindustriallook/industrial_colors.test.cpp
  FUZZ_TARGETS
    libindustriallook/industrial_control_look.fuzz.cpp
    libindustriallook/industrial_window_decorator.fuzz.cpp)
