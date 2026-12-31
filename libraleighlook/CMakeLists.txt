# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libraleighlook/libraleighlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libraleighlook VERSION 0.1.0
  DESCRIPTION "The look Raleigh for NewGUI"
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

add_look_package(raleigh
  SOURCES
    libraleighlook/raleigh_colors.cpp
    libraleighlook/raleigh_control_look.cpp
    libraleighlook/raleigh_control_look_containers.cpp
    libraleighlook/raleigh_control_look_lists.cpp
    libraleighlook/raleigh_drawing.cpp
    libraleighlook/raleigh_palette.cpp
    libraleighlook/raleigh_window_decorator.cpp
  PLUGIN_SOURCE libraleighlook/raleigh_look_plugin.cpp
  HEADERS
    libraleighlook/raleigh_look.hpp
  PRIVATE_HEADERS
    libraleighlook/private/raleigh_colors.hpp
    libraleighlook/private/raleigh_control_look.hpp
    libraleighlook/private/raleigh_drawing.hpp
    libraleighlook/private/raleigh_window_decorator.hpp
  UNIT_TESTS
    libraleighlook/raleigh_colors.test.cpp
  FUZZ_TARGETS
    libraleighlook/raleigh_control_look.fuzz.cpp
    libraleighlook/raleigh_window_decorator.fuzz.cpp)
