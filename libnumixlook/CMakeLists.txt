# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libnumixlook/libnumixlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libnumixlook VERSION 0.1.0
  DESCRIPTION "Numix, the look of the theme Numix, for NewGUI"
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

add_look_package(numix
  SOURCES
    libnumixlook/numix_colors.cpp
    libnumixlook/numix_control_look.cpp
    libnumixlook/numix_control_look_containers.cpp
    libnumixlook/numix_control_look_lists.cpp
    libnumixlook/numix_drawing.cpp
    libnumixlook/numix_palette.cpp
    libnumixlook/numix_window_decorator.cpp
  PLUGIN_SOURCE libnumixlook/numix_look_plugin.cpp
  HEADERS
    libnumixlook/numix_look.hpp
  PRIVATE_HEADERS
    libnumixlook/private/numix_colors.hpp
    libnumixlook/private/numix_control_look.hpp
    libnumixlook/private/numix_drawing.hpp
    libnumixlook/private/numix_window_decorator.hpp
  UNIT_TESTS
    libnumixlook/numix_colors.test.cpp
  FUZZ_TARGETS
    libnumixlook/numix_control_look.fuzz.cpp
    libnumixlook/numix_window_decorator.fuzz.cpp)
