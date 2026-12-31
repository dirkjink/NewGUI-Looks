# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libclearlookslook/libclearlookslook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libclearlookslook VERSION 0.1.0
  DESCRIPTION "Clearlooks, the former theme of GNOME 2, for NewGUI"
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

add_look_package(clearlooks
  SOURCES
    libclearlookslook/clearlooks_colors.cpp
    libclearlookslook/clearlooks_control_look.cpp
    libclearlookslook/clearlooks_control_look_containers.cpp
    libclearlookslook/clearlooks_control_look_lists.cpp
    libclearlookslook/clearlooks_drawing.cpp
    libclearlookslook/clearlooks_palette.cpp
    libclearlookslook/clearlooks_window_decorator.cpp
  PLUGIN_SOURCE libclearlookslook/clearlooks_look_plugin.cpp
  HEADERS
    libclearlookslook/clearlooks_look.hpp
  PRIVATE_HEADERS
    libclearlookslook/private/clearlooks_colors.hpp
    libclearlookslook/private/clearlooks_control_look.hpp
    libclearlookslook/private/clearlooks_drawing.hpp
    libclearlookslook/private/clearlooks_window_decorator.hpp
  UNIT_TESTS
    libclearlookslook/clearlooks_colors.test.cpp
  FUZZ_TARGETS
    libclearlookslook/clearlooks_control_look.fuzz.cpp
    libclearlookslook/clearlooks_window_decorator.fuzz.cpp)
