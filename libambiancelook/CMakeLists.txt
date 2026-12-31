# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libambiancelook/libambiancelook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libambiancelook VERSION 0.1.0
  DESCRIPTION "Ambiance, the former theme of Ubuntu, for NewGUI"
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

add_look_package(ambiance
  SOURCES
    libambiancelook/ambiance_colors.cpp
    libambiancelook/ambiance_control_look.cpp
    libambiancelook/ambiance_control_look_containers.cpp
    libambiancelook/ambiance_control_look_lists.cpp
    libambiancelook/ambiance_drawing.cpp
    libambiancelook/ambiance_palette.cpp
    libambiancelook/ambiance_window_decorator.cpp
  PLUGIN_SOURCE libambiancelook/ambiance_look_plugin.cpp
  HEADERS
    libambiancelook/ambiance_look.hpp
  PRIVATE_HEADERS
    libambiancelook/private/ambiance_colors.hpp
    libambiancelook/private/ambiance_control_look.hpp
    libambiancelook/private/ambiance_drawing.hpp
    libambiancelook/private/ambiance_window_decorator.hpp
  UNIT_TESTS
    libambiancelook/ambiance_colors.test.cpp
  FUZZ_TARGETS
    libambiancelook/ambiance_control_look.fuzz.cpp
    libambiancelook/ambiance_window_decorator.fuzz.cpp)
