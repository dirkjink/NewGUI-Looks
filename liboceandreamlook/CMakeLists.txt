# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in liboceandreamlook/liboceandreamlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(liboceandreamlook VERSION 0.1.0
  DESCRIPTION "The look Ocean Dream for NewGUI"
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

add_look_package(oceandream
  PLUGIN_NAME ocean-dream
  SOURCES
    liboceandreamlook/ocean_dream_colors.cpp
    liboceandreamlook/ocean_dream_control_look.cpp
    liboceandreamlook/ocean_dream_control_look_containers.cpp
    liboceandreamlook/ocean_dream_control_look_lists.cpp
    liboceandreamlook/ocean_dream_drawing.cpp
    liboceandreamlook/ocean_dream_palette.cpp
    liboceandreamlook/ocean_dream_window_decorator.cpp
  PLUGIN_SOURCE liboceandreamlook/ocean_dream_look_plugin.cpp
  HEADERS
    liboceandreamlook/ocean_dream_look.hpp
  PRIVATE_HEADERS
    liboceandreamlook/private/ocean_dream_colors.hpp
    liboceandreamlook/private/ocean_dream_control_look.hpp
    liboceandreamlook/private/ocean_dream_drawing.hpp
    liboceandreamlook/private/ocean_dream_window_decorator.hpp
  UNIT_TESTS
    liboceandreamlook/ocean_dream_colors.test.cpp
  FUZZ_TARGETS
    liboceandreamlook/ocean_dream_control_look.fuzz.cpp
    liboceandreamlook/ocean_dream_window_decorator.fuzz.cpp)
