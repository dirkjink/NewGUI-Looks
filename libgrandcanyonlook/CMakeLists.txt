# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libgrandcanyonlook/libgrandcanyonlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libgrandcanyonlook VERSION 0.1.0
  DESCRIPTION "The look Grand Canyon for NewGUI"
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

add_look_package(grandcanyon
  PLUGIN_NAME grand-canyon
  SOURCES
    libgrandcanyonlook/grand_canyon_colors.cpp
    libgrandcanyonlook/grand_canyon_control_look.cpp
    libgrandcanyonlook/grand_canyon_control_look_containers.cpp
    libgrandcanyonlook/grand_canyon_control_look_lists.cpp
    libgrandcanyonlook/grand_canyon_drawing.cpp
    libgrandcanyonlook/grand_canyon_palette.cpp
    libgrandcanyonlook/grand_canyon_window_decorator.cpp
  PLUGIN_SOURCE libgrandcanyonlook/grand_canyon_look_plugin.cpp
  HEADERS
    libgrandcanyonlook/grand_canyon_look.hpp
  PRIVATE_HEADERS
    libgrandcanyonlook/private/grand_canyon_colors.hpp
    libgrandcanyonlook/private/grand_canyon_control_look.hpp
    libgrandcanyonlook/private/grand_canyon_drawing.hpp
    libgrandcanyonlook/private/grand_canyon_window_decorator.hpp
  UNIT_TESTS
    libgrandcanyonlook/grand_canyon_colors.test.cpp
  FUZZ_TARGETS
    libgrandcanyonlook/grand_canyon_control_look.fuzz.cpp
    libgrandcanyonlook/grand_canyon_window_decorator.fuzz.cpp)
