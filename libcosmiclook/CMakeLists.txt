# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libcosmiclook/libcosmiclook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libcosmiclook VERSION 0.1.0
  DESCRIPTION "cosmic, the look of COSMIC, for NewGUI"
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

add_look_package(cosmic
  SOURCES
    libcosmiclook/cosmic_colors.cpp
    libcosmiclook/cosmic_control_look.cpp
    libcosmiclook/cosmic_control_look_containers.cpp
    libcosmiclook/cosmic_control_look_lists.cpp
    libcosmiclook/cosmic_drawing.cpp
    libcosmiclook/cosmic_palette.cpp
    libcosmiclook/cosmic_window_decorator.cpp
  PLUGIN_SOURCE libcosmiclook/cosmic_look_plugin.cpp
  HEADERS
    libcosmiclook/cosmic_look.hpp
  PRIVATE_HEADERS
    libcosmiclook/private/cosmic_colors.hpp
    libcosmiclook/private/cosmic_control_look.hpp
    libcosmiclook/private/cosmic_drawing.hpp
    libcosmiclook/private/cosmic_window_decorator.hpp
  UNIT_TESTS
    libcosmiclook/cosmic_colors.test.cpp
  FUZZ_TARGETS
    libcosmiclook/cosmic_control_look.fuzz.cpp
    libcosmiclook/cosmic_window_decorator.fuzz.cpp)
