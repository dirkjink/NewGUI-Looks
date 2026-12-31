# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libxfcelook/libxfcelook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libxfcelook VERSION 0.1.0
  DESCRIPTION "The look Xfce for NewGUI"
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

add_look_package(xfce
  SOURCES
    libxfcelook/xfce_colors.cpp
    libxfcelook/xfce_control_look.cpp
    libxfcelook/xfce_control_look_containers.cpp
    libxfcelook/xfce_control_look_lists.cpp
    libxfcelook/xfce_drawing.cpp
    libxfcelook/xfce_palette.cpp
    libxfcelook/xfce_window_decorator.cpp
  PLUGIN_SOURCE libxfcelook/xfce_look_plugin.cpp
  HEADERS
    libxfcelook/xfce_look.hpp
  PRIVATE_HEADERS
    libxfcelook/private/xfce_colors.hpp
    libxfcelook/private/xfce_control_look.hpp
    libxfcelook/private/xfce_drawing.hpp
    libxfcelook/private/xfce_window_decorator.hpp
  UNIT_TESTS
    libxfcelook/xfce_colors.test.cpp
  FUZZ_TARGETS
    libxfcelook/xfce_control_look.fuzz.cpp
    libxfcelook/xfce_window_decorator.fuzz.cpp)
