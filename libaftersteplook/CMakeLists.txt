# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libaftersteplook/libaftersteplook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libaftersteplook VERSION 0.1.0
  DESCRIPTION "The look AfterStep for NewGUI"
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

add_look_package(afterstep
  SOURCES
    libaftersteplook/afterstep_colors.cpp
    libaftersteplook/afterstep_control_look.cpp
    libaftersteplook/afterstep_control_look_containers.cpp
    libaftersteplook/afterstep_control_look_lists.cpp
    libaftersteplook/afterstep_drawing.cpp
    libaftersteplook/afterstep_palette.cpp
    libaftersteplook/afterstep_window_decorator.cpp
  PLUGIN_SOURCE libaftersteplook/afterstep_look_plugin.cpp
  HEADERS
    libaftersteplook/afterstep_look.hpp
  PRIVATE_HEADERS
    libaftersteplook/private/afterstep_colors.hpp
    libaftersteplook/private/afterstep_control_look.hpp
    libaftersteplook/private/afterstep_drawing.hpp
    libaftersteplook/private/afterstep_window_decorator.hpp
  UNIT_TESTS
    libaftersteplook/afterstep_colors.test.cpp
  FUZZ_TARGETS
    libaftersteplook/afterstep_control_look.fuzz.cpp
    libaftersteplook/afterstep_window_decorator.fuzz.cpp)
