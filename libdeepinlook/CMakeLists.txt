# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libdeepinlook/libdeepinlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libdeepinlook VERSION 0.1.0
  DESCRIPTION "Deepin, the look of the Deepin desktop, for NewGUI"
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

add_look_package(deepin
  SOURCES
    libdeepinlook/deepin_colors.cpp
    libdeepinlook/deepin_control_look.cpp
    libdeepinlook/deepin_control_look_containers.cpp
    libdeepinlook/deepin_control_look_lists.cpp
    libdeepinlook/deepin_drawing.cpp
    libdeepinlook/deepin_palette.cpp
    libdeepinlook/deepin_window_decorator.cpp
  PLUGIN_SOURCE libdeepinlook/deepin_look_plugin.cpp
  HEADERS
    libdeepinlook/deepin_look.hpp
  PRIVATE_HEADERS
    libdeepinlook/private/deepin_colors.hpp
    libdeepinlook/private/deepin_control_look.hpp
    libdeepinlook/private/deepin_drawing.hpp
    libdeepinlook/private/deepin_window_decorator.hpp
  UNIT_TESTS
    libdeepinlook/deepin_colors.test.cpp
  FUZZ_TARGETS
    libdeepinlook/deepin_control_look.fuzz.cpp
    libdeepinlook/deepin_window_decorator.fuzz.cpp)
