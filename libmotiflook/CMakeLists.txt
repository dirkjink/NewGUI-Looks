# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libmotiflook/libmotiflook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libmotiflook VERSION 0.1.0
  DESCRIPTION "Motif, the look of CDE, for NewGUI"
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

add_look_package(motif
  SOURCES
    libmotiflook/motif_colors.cpp
    libmotiflook/motif_control_look.cpp
    libmotiflook/motif_control_look_containers.cpp
    libmotiflook/motif_control_look_lists.cpp
    libmotiflook/motif_drawing.cpp
    libmotiflook/motif_palette.cpp
    libmotiflook/motif_window_decorator.cpp
  PLUGIN_SOURCE libmotiflook/motif_look_plugin.cpp
  HEADERS
    libmotiflook/motif_look.hpp
  PRIVATE_HEADERS
    libmotiflook/private/motif_colors.hpp
    libmotiflook/private/motif_control_look.hpp
    libmotiflook/private/motif_drawing.hpp
    libmotiflook/private/motif_window_decorator.hpp
  UNIT_TESTS
    libmotiflook/motif_colors.test.cpp
  FUZZ_TARGETS
    libmotiflook/motif_control_look.fuzz.cpp
    libmotiflook/motif_window_decorator.fuzz.cpp)
