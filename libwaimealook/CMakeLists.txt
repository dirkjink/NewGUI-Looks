# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libwaimealook/libwaimealook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libwaimealook VERSION 0.1.0
  DESCRIPTION "The look Waimea for NewGUI"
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

add_look_package(waimea
  SOURCES
    libwaimealook/waimea_colors.cpp
    libwaimealook/waimea_control_look.cpp
    libwaimealook/waimea_control_look_containers.cpp
    libwaimealook/waimea_control_look_lists.cpp
    libwaimealook/waimea_drawing.cpp
    libwaimealook/waimea_palette.cpp
    libwaimealook/waimea_window_decorator.cpp
  PLUGIN_SOURCE libwaimealook/waimea_look_plugin.cpp
  HEADERS
    libwaimealook/waimea_look.hpp
  PRIVATE_HEADERS
    libwaimealook/private/waimea_colors.hpp
    libwaimealook/private/waimea_control_look.hpp
    libwaimealook/private/waimea_drawing.hpp
    libwaimealook/private/waimea_window_decorator.hpp
  UNIT_TESTS
    libwaimealook/waimea_colors.test.cpp
  FUZZ_TARGETS
    libwaimealook/waimea_control_look.fuzz.cpp
    libwaimealook/waimea_window_decorator.fuzz.cpp)
