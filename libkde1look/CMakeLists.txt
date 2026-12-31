# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libkde1look/libkde1look/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libkde1look VERSION 0.1.0
  DESCRIPTION "The look KDE 1 for NewGUI"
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

add_look_package(kde1
  SOURCES
    libkde1look/kde1_colors.cpp
    libkde1look/kde1_control_look.cpp
    libkde1look/kde1_control_look_containers.cpp
    libkde1look/kde1_control_look_lists.cpp
    libkde1look/kde1_drawing.cpp
    libkde1look/kde1_palette.cpp
    libkde1look/kde1_window_decorator.cpp
  PLUGIN_SOURCE libkde1look/kde1_look_plugin.cpp
  HEADERS
    libkde1look/kde1_look.hpp
  PRIVATE_HEADERS
    libkde1look/private/kde1_colors.hpp
    libkde1look/private/kde1_control_look.hpp
    libkde1look/private/kde1_drawing.hpp
    libkde1look/private/kde1_window_decorator.hpp
  UNIT_TESTS
    libkde1look/kde1_colors.test.cpp
  FUZZ_TARGETS
    libkde1look/kde1_control_look.fuzz.cpp
    libkde1look/kde1_window_decorator.fuzz.cpp)
