# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libcruxlook/libcruxlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libcruxlook VERSION 0.1.0
  DESCRIPTION "The look Crux of Eazel for NewGUI"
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

add_look_package(crux
  SOURCES
    libcruxlook/crux_colors.cpp
    libcruxlook/crux_control_look.cpp
    libcruxlook/crux_control_look_containers.cpp
    libcruxlook/crux_control_look_lists.cpp
    libcruxlook/crux_drawing.cpp
    libcruxlook/crux_palette.cpp
    libcruxlook/crux_window_decorator.cpp
  PLUGIN_SOURCE libcruxlook/crux_look_plugin.cpp
  HEADERS
    libcruxlook/crux_look.hpp
  PRIVATE_HEADERS
    libcruxlook/private/crux_colors.hpp
    libcruxlook/private/crux_control_look.hpp
    libcruxlook/private/crux_drawing.hpp
    libcruxlook/private/crux_window_decorator.hpp
  UNIT_TESTS
    libcruxlook/crux_colors.test.cpp
  FUZZ_TARGETS
    libcruxlook/crux_control_look.fuzz.cpp
    libcruxlook/crux_window_decorator.fuzz.cpp)
