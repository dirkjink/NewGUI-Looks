# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libmentalook/libmentalook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libmentalook VERSION 0.1.0
  DESCRIPTION "Menta, a look of the MATE desktop, for NewGUI"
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

add_look_package(menta
  SOURCES
    libmentalook/menta_colors.cpp
    libmentalook/menta_control_look.cpp
    libmentalook/menta_control_look_containers.cpp
    libmentalook/menta_control_look_lists.cpp
    libmentalook/menta_drawing.cpp
    libmentalook/menta_palette.cpp
    libmentalook/menta_window_decorator.cpp
  PLUGIN_SOURCE libmentalook/menta_look_plugin.cpp
  HEADERS
    libmentalook/menta_look.hpp
  PRIVATE_HEADERS
    libmentalook/private/menta_colors.hpp
    libmentalook/private/menta_control_look.hpp
    libmentalook/private/menta_drawing.hpp
    libmentalook/private/menta_window_decorator.hpp
  UNIT_TESTS
    libmentalook/menta_colors.test.cpp
  FUZZ_TARGETS
    libmentalook/menta_control_look.fuzz.cpp
    libmentalook/menta_window_decorator.fuzz.cpp)
