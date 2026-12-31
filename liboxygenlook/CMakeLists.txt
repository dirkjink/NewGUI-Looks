# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in liboxygenlook/liboxygenlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(liboxygenlook VERSION 0.1.0
  DESCRIPTION "Oxygen, the look of KDE's Plasma 4, for NewGUI"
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

add_look_package(oxygen
  SOURCES
    liboxygenlook/oxygen_colors.cpp
    liboxygenlook/oxygen_control_look.cpp
    liboxygenlook/oxygen_control_look_containers.cpp
    liboxygenlook/oxygen_control_look_lists.cpp
    liboxygenlook/oxygen_drawing.cpp
    liboxygenlook/oxygen_palette.cpp
    liboxygenlook/oxygen_window_decorator.cpp
  PLUGIN_SOURCE liboxygenlook/oxygen_look_plugin.cpp
  HEADERS
    liboxygenlook/oxygen_look.hpp
  PRIVATE_HEADERS
    liboxygenlook/private/oxygen_colors.hpp
    liboxygenlook/private/oxygen_control_look.hpp
    liboxygenlook/private/oxygen_drawing.hpp
    liboxygenlook/private/oxygen_window_decorator.hpp
  UNIT_TESTS
    liboxygenlook/oxygen_colors.test.cpp
  FUZZ_TARGETS
    liboxygenlook/oxygen_control_look.fuzz.cpp
    liboxygenlook/oxygen_window_decorator.fuzz.cpp)
