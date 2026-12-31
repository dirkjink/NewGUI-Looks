# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libbluecurvelook/libbluecurvelook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libbluecurvelook VERSION 0.1.0
  DESCRIPTION "The look Bluecurve of Red Hat Linux for NewGUI"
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

add_look_package(bluecurve
  SOURCES
    libbluecurvelook/bluecurve_colors.cpp
    libbluecurvelook/bluecurve_control_look.cpp
    libbluecurvelook/bluecurve_control_look_containers.cpp
    libbluecurvelook/bluecurve_control_look_lists.cpp
    libbluecurvelook/bluecurve_drawing.cpp
    libbluecurvelook/bluecurve_palette.cpp
    libbluecurvelook/bluecurve_window_decorator.cpp
  PLUGIN_SOURCE libbluecurvelook/bluecurve_look_plugin.cpp
  HEADERS
    libbluecurvelook/bluecurve_look.hpp
  PRIVATE_HEADERS
    libbluecurvelook/private/bluecurve_colors.hpp
    libbluecurvelook/private/bluecurve_control_look.hpp
    libbluecurvelook/private/bluecurve_drawing.hpp
    libbluecurvelook/private/bluecurve_window_decorator.hpp
  UNIT_TESTS
    libbluecurvelook/bluecurve_colors.test.cpp
  FUZZ_TARGETS
    libbluecurvelook/bluecurve_control_look.fuzz.cpp
    libbluecurvelook/bluecurve_window_decorator.fuzz.cpp)
