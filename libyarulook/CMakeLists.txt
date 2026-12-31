# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libyarulook/libyarulook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libyarulook VERSION 0.1.0
  DESCRIPTION "Yaru, the look of the Ubuntu desktop, for NewGUI"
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

add_look_package(yaru
  SOURCES
    libyarulook/yaru_colors.cpp
    libyarulook/yaru_control_look.cpp
    libyarulook/yaru_control_look_containers.cpp
    libyarulook/yaru_control_look_lists.cpp
    libyarulook/yaru_drawing.cpp
    libyarulook/yaru_palette.cpp
    libyarulook/yaru_window_decorator.cpp
  PLUGIN_SOURCE libyarulook/yaru_look_plugin.cpp
  HEADERS
    libyarulook/yaru_look.hpp
  PRIVATE_HEADERS
    libyarulook/private/yaru_colors.hpp
    libyarulook/private/yaru_control_look.hpp
    libyarulook/private/yaru_drawing.hpp
    libyarulook/private/yaru_window_decorator.hpp
  UNIT_TESTS
    libyarulook/yaru_colors.test.cpp
  FUZZ_TARGETS
    libyarulook/yaru_control_look.fuzz.cpp
    libyarulook/yaru_window_decorator.fuzz.cpp)
