# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libriscoslook/libriscoslook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libriscoslook VERSION 0.1.0
  DESCRIPTION "The look of RISC OS for NewGUI"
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

add_look_package(riscos
  PLUGIN_NAME risc-os
  SOURCES
    libriscoslook/risc_os_colors.cpp
    libriscoslook/risc_os_control_look.cpp
    libriscoslook/risc_os_control_look_containers.cpp
    libriscoslook/risc_os_control_look_lists.cpp
    libriscoslook/risc_os_drawing.cpp
    libriscoslook/risc_os_palette.cpp
    libriscoslook/risc_os_window_decorator.cpp
  PLUGIN_SOURCE libriscoslook/risc_os_look_plugin.cpp
  HEADERS
    libriscoslook/risc_os_look.hpp
  PRIVATE_HEADERS
    libriscoslook/private/risc_os_colors.hpp
    libriscoslook/private/risc_os_control_look.hpp
    libriscoslook/private/risc_os_drawing.hpp
    libriscoslook/private/risc_os_window_decorator.hpp
  UNIT_TESTS
    libriscoslook/risc_os_colors.test.cpp
  FUZZ_TARGETS
    libriscoslook/risc_os_control_look.fuzz.cpp
    libriscoslook/risc_os_window_decorator.fuzz.cpp)
