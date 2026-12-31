# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libkde2look/libkde2look/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libkde2look VERSION 0.1.0
  DESCRIPTION "The look KDE 2 for NewGUI"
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

add_look_package(kde2
  SOURCES
    libkde2look/kde2_colors.cpp
    libkde2look/kde2_control_look.cpp
    libkde2look/kde2_control_look_containers.cpp
    libkde2look/kde2_control_look_lists.cpp
    libkde2look/kde2_drawing.cpp
    libkde2look/kde2_palette.cpp
    libkde2look/kde2_window_decorator.cpp
  PLUGIN_SOURCE libkde2look/kde2_look_plugin.cpp
  HEADERS
    libkde2look/kde2_look.hpp
  PRIVATE_HEADERS
    libkde2look/private/kde2_colors.hpp
    libkde2look/private/kde2_control_look.hpp
    libkde2look/private/kde2_drawing.hpp
    libkde2look/private/kde2_window_decorator.hpp
  UNIT_TESTS
    libkde2look/kde2_colors.test.cpp
  FUZZ_TARGETS
    libkde2look/kde2_control_look.fuzz.cpp
    libkde2look/kde2_window_decorator.fuzz.cpp)
