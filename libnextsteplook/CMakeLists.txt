# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libnextsteplook/libnextsteplook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libnextsteplook VERSION 0.1.0
  DESCRIPTION "The look of NeXTSTEP for NewGUI"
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

add_look_package(nextstep
  SOURCES
    libnextsteplook/nextstep_colors.cpp
    libnextsteplook/nextstep_control_look.cpp
    libnextsteplook/nextstep_control_look_containers.cpp
    libnextsteplook/nextstep_control_look_lists.cpp
    libnextsteplook/nextstep_drawing.cpp
    libnextsteplook/nextstep_palette.cpp
    libnextsteplook/nextstep_window_decorator.cpp
  PLUGIN_SOURCE libnextsteplook/nextstep_look_plugin.cpp
  HEADERS
    libnextsteplook/nextstep_look.hpp
  PRIVATE_HEADERS
    libnextsteplook/private/nextstep_colors.hpp
    libnextsteplook/private/nextstep_control_look.hpp
    libnextsteplook/private/nextstep_drawing.hpp
    libnextsteplook/private/nextstep_window_decorator.hpp
  UNIT_TESTS
    libnextsteplook/nextstep_colors.test.cpp
  FUZZ_TARGETS
    libnextsteplook/nextstep_control_look.fuzz.cpp
    libnextsteplook/nextstep_window_decorator.fuzz.cpp)
