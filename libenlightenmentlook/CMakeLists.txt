# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libenlightenmentlook/libenlightenmentlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libenlightenmentlook VERSION 0.1.0
  DESCRIPTION "Enlightenment, the look of the Enlightenment desktop, for NewGUI"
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

add_look_package(enlightenment
  SOURCES
    libenlightenmentlook/enlightenment_colors.cpp
    libenlightenmentlook/enlightenment_control_look.cpp
    libenlightenmentlook/enlightenment_control_look_containers.cpp
    libenlightenmentlook/enlightenment_control_look_lists.cpp
    libenlightenmentlook/enlightenment_drawing.cpp
    libenlightenmentlook/enlightenment_palette.cpp
    libenlightenmentlook/enlightenment_window_decorator.cpp
  PLUGIN_SOURCE libenlightenmentlook/enlightenment_look_plugin.cpp
  HEADERS
    libenlightenmentlook/enlightenment_look.hpp
  PRIVATE_HEADERS
    libenlightenmentlook/private/enlightenment_colors.hpp
    libenlightenmentlook/private/enlightenment_control_look.hpp
    libenlightenmentlook/private/enlightenment_drawing.hpp
    libenlightenmentlook/private/enlightenment_window_decorator.hpp
  UNIT_TESTS
    libenlightenmentlook/enlightenment_colors.test.cpp
  FUZZ_TARGETS
    libenlightenmentlook/enlightenment_control_look.fuzz.cpp
    libenlightenmentlook/enlightenment_window_decorator.fuzz.cpp)
