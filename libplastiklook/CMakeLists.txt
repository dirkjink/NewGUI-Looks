# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libplastiklook/libplastiklook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libplastiklook VERSION 0.1.0
  DESCRIPTION "The look of KDE 3's style Plastik for NewGUI"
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

add_look_package(plastik
  SOURCES
    libplastiklook/plastik_colors.cpp
    libplastiklook/plastik_control_look.cpp
    libplastiklook/plastik_control_look_containers.cpp
    libplastiklook/plastik_control_look_lists.cpp
    libplastiklook/plastik_drawing.cpp
    libplastiklook/plastik_palette.cpp
    libplastiklook/plastik_window_decorator.cpp
  PLUGIN_SOURCE libplastiklook/plastik_look_plugin.cpp
  HEADERS
    libplastiklook/plastik_look.hpp
  PRIVATE_HEADERS
    libplastiklook/private/plastik_colors.hpp
    libplastiklook/private/plastik_control_look.hpp
    libplastiklook/private/plastik_drawing.hpp
    libplastiklook/private/plastik_window_decorator.hpp
  UNIT_TESTS
    libplastiklook/plastik_colors.test.cpp
  FUZZ_TARGETS
    libplastiklook/plastik_control_look.fuzz.cpp
    libplastiklook/plastik_window_decorator.fuzz.cpp)
