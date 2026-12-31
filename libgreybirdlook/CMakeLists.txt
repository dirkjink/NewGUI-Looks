# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libgreybirdlook/libgreybirdlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libgreybirdlook VERSION 0.1.0
  DESCRIPTION "Greybird, the look of the Xfce desktop in Xubuntu, for NewGUI"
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

add_look_package(greybird
  SOURCES
    libgreybirdlook/greybird_colors.cpp
    libgreybirdlook/greybird_control_look.cpp
    libgreybirdlook/greybird_control_look_containers.cpp
    libgreybirdlook/greybird_control_look_lists.cpp
    libgreybirdlook/greybird_drawing.cpp
    libgreybirdlook/greybird_palette.cpp
    libgreybirdlook/greybird_window_decorator.cpp
  PLUGIN_SOURCE libgreybirdlook/greybird_look_plugin.cpp
  HEADERS
    libgreybirdlook/greybird_look.hpp
  PRIVATE_HEADERS
    libgreybirdlook/private/greybird_colors.hpp
    libgreybirdlook/private/greybird_control_look.hpp
    libgreybirdlook/private/greybird_drawing.hpp
    libgreybirdlook/private/greybird_window_decorator.hpp
  UNIT_TESTS
    libgreybirdlook/greybird_colors.test.cpp
  FUZZ_TARGETS
    libgreybirdlook/greybird_control_look.fuzz.cpp
    libgreybirdlook/greybird_window_decorator.fuzz.cpp)
