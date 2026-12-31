# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libfusionlook/libfusionlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libfusionlook VERSION 0.1.0
  DESCRIPTION "The look of Qt's style Fusion for NewGUI"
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

add_look_package(fusion
  SOURCES
    libfusionlook/fusion_colors.cpp
    libfusionlook/fusion_control_look.cpp
    libfusionlook/fusion_control_look_containers.cpp
    libfusionlook/fusion_control_look_lists.cpp
    libfusionlook/fusion_drawing.cpp
    libfusionlook/fusion_palette.cpp
    libfusionlook/fusion_window_decorator.cpp
  PLUGIN_SOURCE libfusionlook/fusion_look_plugin.cpp
  HEADERS
    libfusionlook/fusion_look.hpp
  PRIVATE_HEADERS
    libfusionlook/private/fusion_colors.hpp
    libfusionlook/private/fusion_control_look.hpp
    libfusionlook/private/fusion_drawing.hpp
    libfusionlook/private/fusion_window_decorator.hpp
  UNIT_TESTS
    libfusionlook/fusion_colors.test.cpp
  FUZZ_TARGETS
    libfusionlook/fusion_control_look.fuzz.cpp
    libfusionlook/fusion_window_decorator.fuzz.cpp)
