# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libgemlook/libgemlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libgemlook VERSION 0.1.0
  DESCRIPTION "The look of GEM on the Atari ST for NewGUI"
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

add_look_package(gem
  SOURCES
    libgemlook/gem_colors.cpp
    libgemlook/gem_control_look.cpp
    libgemlook/gem_control_look_containers.cpp
    libgemlook/gem_control_look_lists.cpp
    libgemlook/gem_drawing.cpp
    libgemlook/gem_palette.cpp
    libgemlook/gem_window_decorator.cpp
  PLUGIN_SOURCE libgemlook/gem_look_plugin.cpp
  HEADERS
    libgemlook/gem_look.hpp
  PRIVATE_HEADERS
    libgemlook/private/gem_colors.hpp
    libgemlook/private/gem_control_look.hpp
    libgemlook/private/gem_drawing.hpp
    libgemlook/private/gem_window_decorator.hpp
  UNIT_TESTS
    libgemlook/gem_colors.test.cpp
  FUZZ_TARGETS
    libgemlook/gem_control_look.fuzz.cpp
    libgemlook/gem_window_decorator.fuzz.cpp)
