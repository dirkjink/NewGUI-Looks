# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libbreezelook/libbreezelook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libbreezelook VERSION 0.1.0
  DESCRIPTION "Breeze, the look of the KDE Plasma desktop, for NewGUI"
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

add_look_package(breeze
  SOURCES
    libbreezelook/breeze_colors.cpp
    libbreezelook/breeze_control_look.cpp
    libbreezelook/breeze_control_look_containers.cpp
    libbreezelook/breeze_control_look_lists.cpp
    libbreezelook/breeze_drawing.cpp
    libbreezelook/breeze_palette.cpp
    libbreezelook/breeze_window_decorator.cpp
  PLUGIN_SOURCE libbreezelook/breeze_look_plugin.cpp
  HEADERS
    libbreezelook/breeze_look.hpp
  PRIVATE_HEADERS
    libbreezelook/private/breeze_colors.hpp
    libbreezelook/private/breeze_control_look.hpp
    libbreezelook/private/breeze_drawing.hpp
    libbreezelook/private/breeze_window_decorator.hpp
  UNIT_TESTS
    libbreezelook/breeze_colors.test.cpp
  FUZZ_TARGETS
    libbreezelook/breeze_control_look.fuzz.cpp
    libbreezelook/breeze_window_decorator.fuzz.cpp)
