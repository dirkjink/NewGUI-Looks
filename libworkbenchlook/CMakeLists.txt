# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libworkbenchlook/libworkbenchlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libworkbenchlook VERSION 0.1.0
  DESCRIPTION "The look of the Amiga's Workbench for NewGUI"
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

add_look_package(workbench
  SOURCES
    libworkbenchlook/workbench_colors.cpp
    libworkbenchlook/workbench_control_look.cpp
    libworkbenchlook/workbench_control_look_containers.cpp
    libworkbenchlook/workbench_control_look_lists.cpp
    libworkbenchlook/workbench_drawing.cpp
    libworkbenchlook/workbench_palette.cpp
    libworkbenchlook/workbench_window_decorator.cpp
  PLUGIN_SOURCE libworkbenchlook/workbench_look_plugin.cpp
  HEADERS
    libworkbenchlook/workbench_look.hpp
  PRIVATE_HEADERS
    libworkbenchlook/private/workbench_colors.hpp
    libworkbenchlook/private/workbench_control_look.hpp
    libworkbenchlook/private/workbench_drawing.hpp
    libworkbenchlook/private/workbench_window_decorator.hpp
  UNIT_TESTS
    libworkbenchlook/workbench_colors.test.cpp
  FUZZ_TARGETS
    libworkbenchlook/workbench_control_look.fuzz.cpp
    libworkbenchlook/workbench_window_decorator.fuzz.cpp)
