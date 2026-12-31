# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in liboroboruslook/liboroboruslook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(liboroboruslook VERSION 0.1.0
  DESCRIPTION "The look Oroborus for NewGUI"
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

add_look_package(oroborus
  SOURCES
    liboroboruslook/oroborus_colors.cpp
    liboroboruslook/oroborus_control_look.cpp
    liboroboruslook/oroborus_control_look_containers.cpp
    liboroboruslook/oroborus_control_look_lists.cpp
    liboroboruslook/oroborus_drawing.cpp
    liboroboruslook/oroborus_palette.cpp
    liboroboruslook/oroborus_window_decorator.cpp
  PLUGIN_SOURCE liboroboruslook/oroborus_look_plugin.cpp
  HEADERS
    liboroboruslook/oroborus_look.hpp
  PRIVATE_HEADERS
    liboroboruslook/private/oroborus_colors.hpp
    liboroboruslook/private/oroborus_control_look.hpp
    liboroboruslook/private/oroborus_drawing.hpp
    liboroboruslook/private/oroborus_window_decorator.hpp
  UNIT_TESTS
    liboroboruslook/oroborus_colors.test.cpp
  FUZZ_TARGETS
    liboroboruslook/oroborus_control_look.fuzz.cpp
    liboroboruslook/oroborus_window_decorator.fuzz.cpp)
