# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libadwaitalook/libadwaitalook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libadwaitalook VERSION 0.1.0
  DESCRIPTION "Adwaita, the look of the GNOME desktop, for NewGUI"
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

add_look_package(adwaita
  SOURCES
    libadwaitalook/adwaita_colors.cpp
    libadwaitalook/adwaita_control_look.cpp
    libadwaitalook/adwaita_control_look_containers.cpp
    libadwaitalook/adwaita_control_look_lists.cpp
    libadwaitalook/adwaita_drawing.cpp
    libadwaitalook/adwaita_palette.cpp
    libadwaitalook/adwaita_window_decorator.cpp
  PLUGIN_SOURCE libadwaitalook/adwaita_look_plugin.cpp
  HEADERS
    libadwaitalook/adwaita_look.hpp
  PRIVATE_HEADERS
    libadwaitalook/private/adwaita_colors.hpp
    libadwaitalook/private/adwaita_control_look.hpp
    libadwaitalook/private/adwaita_drawing.hpp
    libadwaitalook/private/adwaita_window_decorator.hpp
  UNIT_TESTS
    libadwaitalook/adwaita_colors.test.cpp
  FUZZ_TARGETS
    libadwaitalook/adwaita_control_look.fuzz.cpp
    libadwaitalook/adwaita_window_decorator.fuzz.cpp)
