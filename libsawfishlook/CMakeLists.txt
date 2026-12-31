# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libsawfishlook/libsawfishlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libsawfishlook VERSION 0.1.0
  DESCRIPTION "The look Sawfish for NewGUI"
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

add_look_package(sawfish
  SOURCES
    libsawfishlook/sawfish_colors.cpp
    libsawfishlook/sawfish_control_look.cpp
    libsawfishlook/sawfish_control_look_containers.cpp
    libsawfishlook/sawfish_control_look_lists.cpp
    libsawfishlook/sawfish_drawing.cpp
    libsawfishlook/sawfish_palette.cpp
    libsawfishlook/sawfish_window_decorator.cpp
  PLUGIN_SOURCE libsawfishlook/sawfish_look_plugin.cpp
  HEADERS
    libsawfishlook/sawfish_look.hpp
  PRIVATE_HEADERS
    libsawfishlook/private/sawfish_colors.hpp
    libsawfishlook/private/sawfish_control_look.hpp
    libsawfishlook/private/sawfish_drawing.hpp
    libsawfishlook/private/sawfish_window_decorator.hpp
  UNIT_TESTS
    libsawfishlook/sawfish_colors.test.cpp
  FUZZ_TARGETS
    libsawfishlook/sawfish_control_look.fuzz.cpp
    libsawfishlook/sawfish_window_decorator.fuzz.cpp)
