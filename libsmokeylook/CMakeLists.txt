# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libsmokeylook/libsmokeylook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libsmokeylook VERSION 0.1.0
  DESCRIPTION "The look Smokey for NewGUI"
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

add_look_package(smokey
  SOURCES
    libsmokeylook/smokey_colors.cpp
    libsmokeylook/smokey_control_look.cpp
    libsmokeylook/smokey_control_look_containers.cpp
    libsmokeylook/smokey_control_look_lists.cpp
    libsmokeylook/smokey_drawing.cpp
    libsmokeylook/smokey_palette.cpp
    libsmokeylook/smokey_window_decorator.cpp
  PLUGIN_SOURCE libsmokeylook/smokey_look_plugin.cpp
  HEADERS
    libsmokeylook/smokey_look.hpp
  PRIVATE_HEADERS
    libsmokeylook/private/smokey_colors.hpp
    libsmokeylook/private/smokey_control_look.hpp
    libsmokeylook/private/smokey_drawing.hpp
    libsmokeylook/private/smokey_window_decorator.hpp
  UNIT_TESTS
    libsmokeylook/smokey_colors.test.cpp
  FUZZ_TARGETS
    libsmokeylook/smokey_control_look.fuzz.cpp
    libsmokeylook/smokey_window_decorator.fuzz.cpp)
