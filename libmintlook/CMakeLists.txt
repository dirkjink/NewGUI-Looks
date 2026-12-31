# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libmintlook/libmintlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libmintlook VERSION 0.1.0
  DESCRIPTION "Mint-Y, the look of Linux Mint, for NewGUI"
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

add_look_package(mint
  SOURCES
    libmintlook/mint_colors.cpp
    libmintlook/mint_control_look.cpp
    libmintlook/mint_control_look_containers.cpp
    libmintlook/mint_control_look_lists.cpp
    libmintlook/mint_drawing.cpp
    libmintlook/mint_palette.cpp
    libmintlook/mint_window_decorator.cpp
  PLUGIN_SOURCE libmintlook/mint_look_plugin.cpp
  HEADERS
    libmintlook/mint_look.hpp
  PRIVATE_HEADERS
    libmintlook/private/mint_colors.hpp
    libmintlook/private/mint_control_look.hpp
    libmintlook/private/mint_drawing.hpp
    libmintlook/private/mint_window_decorator.hpp
  UNIT_TESTS
    libmintlook/mint_colors.test.cpp
  FUZZ_TARGETS
    libmintlook/mint_control_look.fuzz.cpp
    libmintlook/mint_window_decorator.fuzz.cpp)
