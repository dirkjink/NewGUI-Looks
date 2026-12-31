# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libmetallook/libmetallook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libmetallook VERSION 0.1.0
  DESCRIPTION "The look of Java's Metal for NewGUI"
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

add_look_package(metal
  SOURCES
    libmetallook/metal_colors.cpp
    libmetallook/metal_control_look.cpp
    libmetallook/metal_control_look_containers.cpp
    libmetallook/metal_control_look_lists.cpp
    libmetallook/metal_drawing.cpp
    libmetallook/metal_palette.cpp
    libmetallook/metal_window_decorator.cpp
  PLUGIN_SOURCE libmetallook/metal_look_plugin.cpp
  HEADERS
    libmetallook/metal_look.hpp
  PRIVATE_HEADERS
    libmetallook/private/metal_colors.hpp
    libmetallook/private/metal_control_look.hpp
    libmetallook/private/metal_drawing.hpp
    libmetallook/private/metal_window_decorator.hpp
  UNIT_TESTS
    libmetallook/metal_colors.test.cpp
  FUZZ_TARGETS
    libmetallook/metal_control_look.fuzz.cpp
    libmetallook/metal_window_decorator.fuzz.cpp)
