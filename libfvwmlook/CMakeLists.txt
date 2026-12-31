# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libfvwmlook/libfvwmlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libfvwmlook VERSION 0.1.0
  DESCRIPTION "The look of OpenBSD with the window manager fvwm for NewGUI"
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

add_look_package(fvwm
  # The controls are those of the look Athena, OpenBSD's own programs being
  # drawn by the Athena widgets.
  LOOKS athena
  SOURCES
    libfvwmlook/fvwm_colors.cpp
    libfvwmlook/fvwm_look.cpp
    libfvwmlook/fvwm_palette.cpp
    libfvwmlook/fvwm_window_decorator.cpp
  PLUGIN_SOURCE libfvwmlook/fvwm_look_plugin.cpp
  HEADERS
    libfvwmlook/fvwm_look.hpp
  PRIVATE_HEADERS
    libfvwmlook/private/fvwm_colors.hpp
    libfvwmlook/private/fvwm_variant.hpp
    libfvwmlook/private/fvwm_window_decorator.hpp
  UNIT_TESTS
    libfvwmlook/fvwm_colors.test.cpp
  FUZZ_TARGETS
    libfvwmlook/fvwm_window_decorator.fuzz.cpp)
