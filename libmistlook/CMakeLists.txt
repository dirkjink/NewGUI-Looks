# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libmistlook/libmistlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libmistlook VERSION 0.1.0
  DESCRIPTION "The look Mist for NewGUI"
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

add_look_package(mist
  SOURCES
    libmistlook/mist_colors.cpp
    libmistlook/mist_control_look.cpp
    libmistlook/mist_control_look_containers.cpp
    libmistlook/mist_control_look_lists.cpp
    libmistlook/mist_drawing.cpp
    libmistlook/mist_palette.cpp
    libmistlook/mist_window_decorator.cpp
  PLUGIN_SOURCE libmistlook/mist_look_plugin.cpp
  HEADERS
    libmistlook/mist_look.hpp
  PRIVATE_HEADERS
    libmistlook/private/mist_colors.hpp
    libmistlook/private/mist_control_look.hpp
    libmistlook/private/mist_drawing.hpp
    libmistlook/private/mist_window_decorator.hpp
  UNIT_TESTS
    libmistlook/mist_colors.test.cpp
  FUZZ_TARGETS
    libmistlook/mist_control_look.fuzz.cpp
    libmistlook/mist_window_decorator.fuzz.cpp)
