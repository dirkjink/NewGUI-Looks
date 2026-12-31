# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libopenboxlook/libopenboxlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libopenboxlook VERSION 0.1.0
  DESCRIPTION "The look Openbox for NewGUI"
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

add_look_package(openbox
  SOURCES
    libopenboxlook/openbox_colors.cpp
    libopenboxlook/openbox_control_look.cpp
    libopenboxlook/openbox_control_look_containers.cpp
    libopenboxlook/openbox_control_look_lists.cpp
    libopenboxlook/openbox_drawing.cpp
    libopenboxlook/openbox_palette.cpp
    libopenboxlook/openbox_window_decorator.cpp
  PLUGIN_SOURCE libopenboxlook/openbox_look_plugin.cpp
  HEADERS
    libopenboxlook/openbox_look.hpp
  PRIVATE_HEADERS
    libopenboxlook/private/openbox_colors.hpp
    libopenboxlook/private/openbox_control_look.hpp
    libopenboxlook/private/openbox_drawing.hpp
    libopenboxlook/private/openbox_window_decorator.hpp
  UNIT_TESTS
    libopenboxlook/openbox_colors.test.cpp
  FUZZ_TARGETS
    libopenboxlook/openbox_control_look.fuzz.cpp
    libopenboxlook/openbox_window_decorator.fuzz.cpp)
