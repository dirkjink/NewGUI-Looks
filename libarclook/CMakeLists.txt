# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libarclook/libarclook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libarclook VERSION 0.1.0
  DESCRIPTION "Arc, the look of the theme Arc, for NewGUI"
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

add_look_package(arc
  SOURCES
    libarclook/arc_colors.cpp
    libarclook/arc_control_look.cpp
    libarclook/arc_control_look_containers.cpp
    libarclook/arc_control_look_lists.cpp
    libarclook/arc_drawing.cpp
    libarclook/arc_palette.cpp
    libarclook/arc_window_decorator.cpp
  PLUGIN_SOURCE libarclook/arc_look_plugin.cpp
  HEADERS
    libarclook/arc_look.hpp
  PRIVATE_HEADERS
    libarclook/private/arc_colors.hpp
    libarclook/private/arc_control_look.hpp
    libarclook/private/arc_drawing.hpp
    libarclook/private/arc_window_decorator.hpp
  UNIT_TESTS
    libarclook/arc_colors.test.cpp
  FUZZ_TARGETS
    libarclook/arc_control_look.fuzz.cpp
    libarclook/arc_window_decorator.fuzz.cpp)
