# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libctwmlook/libctwmlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libctwmlook VERSION 0.1.0
  DESCRIPTION "The look of NetBSD with the window manager ctwm for NewGUI"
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

add_look_package(ctwm
  # The controls are those of the look Athena, NetBSD's own programs being
  # drawn by the Athena widgets.
  LOOKS athena
  SOURCES
    libctwmlook/ctwm_colors.cpp
    libctwmlook/ctwm_look.cpp
    libctwmlook/ctwm_palette.cpp
    libctwmlook/ctwm_window_decorator.cpp
  PLUGIN_SOURCE libctwmlook/ctwm_look_plugin.cpp
  HEADERS
    libctwmlook/ctwm_look.hpp
  PRIVATE_HEADERS
    libctwmlook/private/ctwm_colors.hpp
    libctwmlook/private/ctwm_variant.hpp
    libctwmlook/private/ctwm_window_decorator.hpp
  UNIT_TESTS
    libctwmlook/ctwm_colors.test.cpp
  FUZZ_TARGETS
    libctwmlook/ctwm_window_decorator.fuzz.cpp)
