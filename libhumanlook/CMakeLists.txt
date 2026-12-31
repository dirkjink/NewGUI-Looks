# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libhumanlook/libhumanlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libhumanlook VERSION 0.1.0
  DESCRIPTION "The look Human of Ubuntu for NewGUI"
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

add_look_package(human
  SOURCES
    libhumanlook/human_colors.cpp
    libhumanlook/human_control_look.cpp
    libhumanlook/human_control_look_containers.cpp
    libhumanlook/human_control_look_lists.cpp
    libhumanlook/human_drawing.cpp
    libhumanlook/human_palette.cpp
    libhumanlook/human_window_decorator.cpp
  PLUGIN_SOURCE libhumanlook/human_look_plugin.cpp
  HEADERS
    libhumanlook/human_look.hpp
  PRIVATE_HEADERS
    libhumanlook/private/human_colors.hpp
    libhumanlook/private/human_control_look.hpp
    libhumanlook/private/human_drawing.hpp
    libhumanlook/private/human_window_decorator.hpp
  UNIT_TESTS
    libhumanlook/human_colors.test.cpp
  FUZZ_TARGETS
    libhumanlook/human_control_look.fuzz.cpp
    libhumanlook/human_window_decorator.fuzz.cpp)
