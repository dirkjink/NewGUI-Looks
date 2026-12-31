# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libenlightenment16look/libenlightenment16look/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libenlightenment16look VERSION 0.1.0
  DESCRIPTION "The look Enlightenment 0.16 for NewGUI"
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

add_look_package(enlightenment16
  SOURCES
    libenlightenment16look/enlightenment16_colors.cpp
    libenlightenment16look/enlightenment16_control_look.cpp
    libenlightenment16look/enlightenment16_control_look_containers.cpp
    libenlightenment16look/enlightenment16_control_look_lists.cpp
    libenlightenment16look/enlightenment16_drawing.cpp
    libenlightenment16look/enlightenment16_palette.cpp
    libenlightenment16look/enlightenment16_window_decorator.cpp
  PLUGIN_SOURCE libenlightenment16look/enlightenment16_look_plugin.cpp
  HEADERS
    libenlightenment16look/enlightenment16_look.hpp
  PRIVATE_HEADERS
    libenlightenment16look/private/enlightenment16_colors.hpp
    libenlightenment16look/private/enlightenment16_control_look.hpp
    libenlightenment16look/private/enlightenment16_drawing.hpp
    libenlightenment16look/private/enlightenment16_window_decorator.hpp
  UNIT_TESTS
    libenlightenment16look/enlightenment16_colors.test.cpp
  FUZZ_TARGETS
    libenlightenment16look/enlightenment16_control_look.fuzz.cpp
    libenlightenment16look/enlightenment16_window_decorator.fuzz.cpp)
