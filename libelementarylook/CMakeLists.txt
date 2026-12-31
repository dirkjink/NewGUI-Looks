# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libelementarylook/libelementarylook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libelementarylook VERSION 0.1.0
  DESCRIPTION "elementary, the look of elementary OS, for NewGUI"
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

add_look_package(elementary
  SOURCES
    libelementarylook/elementary_colors.cpp
    libelementarylook/elementary_control_look.cpp
    libelementarylook/elementary_control_look_containers.cpp
    libelementarylook/elementary_control_look_lists.cpp
    libelementarylook/elementary_drawing.cpp
    libelementarylook/elementary_palette.cpp
    libelementarylook/elementary_window_decorator.cpp
  PLUGIN_SOURCE libelementarylook/elementary_look_plugin.cpp
  HEADERS
    libelementarylook/elementary_look.hpp
  PRIVATE_HEADERS
    libelementarylook/private/elementary_colors.hpp
    libelementarylook/private/elementary_control_look.hpp
    libelementarylook/private/elementary_drawing.hpp
    libelementarylook/private/elementary_window_decorator.hpp
  UNIT_TESTS
    libelementarylook/elementary_colors.test.cpp
  FUZZ_TARGETS
    libelementarylook/elementary_control_look.fuzz.cpp
    libelementarylook/elementary_window_decorator.fuzz.cpp)
