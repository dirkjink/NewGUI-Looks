# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libsyllablelook/libsyllablelook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libsyllablelook VERSION 0.1.0
  DESCRIPTION "The look Syllable for NewGUI"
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

add_look_package(syllable
  SOURCES
    libsyllablelook/syllable_colors.cpp
    libsyllablelook/syllable_control_look.cpp
    libsyllablelook/syllable_control_look_containers.cpp
    libsyllablelook/syllable_control_look_lists.cpp
    libsyllablelook/syllable_drawing.cpp
    libsyllablelook/syllable_palette.cpp
    libsyllablelook/syllable_window_decorator.cpp
  PLUGIN_SOURCE libsyllablelook/syllable_look_plugin.cpp
  HEADERS
    libsyllablelook/syllable_look.hpp
  PRIVATE_HEADERS
    libsyllablelook/private/syllable_colors.hpp
    libsyllablelook/private/syllable_control_look.hpp
    libsyllablelook/private/syllable_drawing.hpp
    libsyllablelook/private/syllable_window_decorator.hpp
  UNIT_TESTS
    libsyllablelook/syllable_colors.test.cpp
  FUZZ_TARGETS
    libsyllablelook/syllable_control_look.fuzz.cpp
    libsyllablelook/syllable_window_decorator.fuzz.cpp)
