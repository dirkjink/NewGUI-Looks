# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libthinicelook/libthinicelook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libthinicelook VERSION 0.1.0
  DESCRIPTION "The look ThinIce for NewGUI"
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

add_look_package(thinice
  SOURCES
    libthinicelook/thinice_colors.cpp
    libthinicelook/thinice_control_look.cpp
    libthinicelook/thinice_control_look_containers.cpp
    libthinicelook/thinice_control_look_lists.cpp
    libthinicelook/thinice_drawing.cpp
    libthinicelook/thinice_palette.cpp
    libthinicelook/thinice_window_decorator.cpp
  PLUGIN_SOURCE libthinicelook/thinice_look_plugin.cpp
  HEADERS
    libthinicelook/thinice_look.hpp
  PRIVATE_HEADERS
    libthinicelook/private/thinice_colors.hpp
    libthinicelook/private/thinice_control_look.hpp
    libthinicelook/private/thinice_drawing.hpp
    libthinicelook/private/thinice_window_decorator.hpp
  UNIT_TESTS
    libthinicelook/thinice_colors.test.cpp
  FUZZ_TARGETS
    libthinicelook/thinice_control_look.fuzz.cpp
    libthinicelook/thinice_window_decorator.fuzz.cpp)
