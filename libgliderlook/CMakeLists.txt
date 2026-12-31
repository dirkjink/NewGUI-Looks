# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libgliderlook/libgliderlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libgliderlook VERSION 0.1.0
  DESCRIPTION "The look Glider for NewGUI"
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

add_look_package(glider
  SOURCES
    libgliderlook/glider_colors.cpp
    libgliderlook/glider_control_look.cpp
    libgliderlook/glider_control_look_containers.cpp
    libgliderlook/glider_control_look_lists.cpp
    libgliderlook/glider_drawing.cpp
    libgliderlook/glider_palette.cpp
    libgliderlook/glider_window_decorator.cpp
  PLUGIN_SOURCE libgliderlook/glider_look_plugin.cpp
  HEADERS
    libgliderlook/glider_look.hpp
  PRIVATE_HEADERS
    libgliderlook/private/glider_colors.hpp
    libgliderlook/private/glider_control_look.hpp
    libgliderlook/private/glider_drawing.hpp
    libgliderlook/private/glider_window_decorator.hpp
  UNIT_TESTS
    libgliderlook/glider_colors.test.cpp
  FUZZ_TARGETS
    libgliderlook/glider_control_look.fuzz.cpp
    libgliderlook/glider_window_decorator.fuzz.cpp)
