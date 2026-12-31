# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libqtcurvelook/libqtcurvelook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libqtcurvelook VERSION 0.1.0
  DESCRIPTION "The look QtCurve for NewGUI"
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

add_look_package(qtcurve
  SOURCES
    libqtcurvelook/qtcurve_colors.cpp
    libqtcurvelook/qtcurve_control_look.cpp
    libqtcurvelook/qtcurve_control_look_containers.cpp
    libqtcurvelook/qtcurve_control_look_lists.cpp
    libqtcurvelook/qtcurve_drawing.cpp
    libqtcurvelook/qtcurve_palette.cpp
    libqtcurvelook/qtcurve_window_decorator.cpp
  PLUGIN_SOURCE libqtcurvelook/qtcurve_look_plugin.cpp
  HEADERS
    libqtcurvelook/qtcurve_look.hpp
  PRIVATE_HEADERS
    libqtcurvelook/private/qtcurve_colors.hpp
    libqtcurvelook/private/qtcurve_control_look.hpp
    libqtcurvelook/private/qtcurve_drawing.hpp
    libqtcurvelook/private/qtcurve_window_decorator.hpp
  UNIT_TESTS
    libqtcurvelook/qtcurve_colors.test.cpp
  FUZZ_TARGETS
    libqtcurvelook/qtcurve_control_look.fuzz.cpp
    libqtcurvelook/qtcurve_window_decorator.fuzz.cpp)
