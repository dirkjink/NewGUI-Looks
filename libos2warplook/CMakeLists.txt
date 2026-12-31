# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libos2warplook/libos2warplook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libos2warplook VERSION 0.1.0
  DESCRIPTION "The look of OS/2 Warp 4 for NewGUI"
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

add_look_package(os2warp
  PLUGIN_NAME os2-warp
  SOURCES
    libos2warplook/os2_warp_colors.cpp
    libos2warplook/os2_warp_control_look.cpp
    libos2warplook/os2_warp_control_look_containers.cpp
    libos2warplook/os2_warp_control_look_lists.cpp
    libos2warplook/os2_warp_drawing.cpp
    libos2warplook/os2_warp_palette.cpp
    libos2warplook/os2_warp_window_decorator.cpp
  PLUGIN_SOURCE libos2warplook/os2_warp_look_plugin.cpp
  HEADERS
    libos2warplook/os2_warp_look.hpp
  PRIVATE_HEADERS
    libos2warplook/private/os2_warp_colors.hpp
    libos2warplook/private/os2_warp_control_look.hpp
    libos2warplook/private/os2_warp_drawing.hpp
    libos2warplook/private/os2_warp_window_decorator.hpp
  UNIT_TESTS
    libos2warplook/os2_warp_colors.test.cpp
  FUZZ_TARGETS
    libos2warplook/os2_warp_control_look.fuzz.cpp
    libos2warplook/os2_warp_window_decorator.fuzz.cpp)
