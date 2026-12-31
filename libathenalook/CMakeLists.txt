# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libathenalook/libathenalook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libathenalook VERSION 0.1.0
  DESCRIPTION "The look of the Athena widgets of X11 for NewGUI"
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

add_look_package(athena
  SOURCES
    libathenalook/athena_colors.cpp
    libathenalook/athena_control_look.cpp
    libathenalook/athena_control_look_containers.cpp
    libathenalook/athena_control_look_lists.cpp
    libathenalook/athena_drawing.cpp
    libathenalook/athena_palette.cpp
    libathenalook/athena_window_decorator.cpp
  PLUGIN_SOURCE libathenalook/athena_look_plugin.cpp
  HEADERS
    libathenalook/athena_look.hpp
  PRIVATE_HEADERS
    libathenalook/private/athena_colors.hpp
    libathenalook/private/athena_control_look.hpp
    libathenalook/private/athena_drawing.hpp
    libathenalook/private/athena_window_decorator.hpp
  UNIT_TESTS
    libathenalook/athena_colors.test.cpp
  FUZZ_TARGETS
    libathenalook/athena_control_look.fuzz.cpp
    libathenalook/athena_window_decorator.fuzz.cpp)

# Plugins of other looks link the static library too (create_athena_variant()).
set_target_properties(libathenalook PROPERTIES POSITION_INDEPENDENT_CODE ON)
