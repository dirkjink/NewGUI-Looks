# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libfluxboxlook/libfluxboxlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libfluxboxlook VERSION 0.1.0
  DESCRIPTION "The look Fluxbox for NewGUI"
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

add_look_package(fluxbox
  SOURCES
    libfluxboxlook/fluxbox_colors.cpp
    libfluxboxlook/fluxbox_control_look.cpp
    libfluxboxlook/fluxbox_control_look_containers.cpp
    libfluxboxlook/fluxbox_control_look_lists.cpp
    libfluxboxlook/fluxbox_drawing.cpp
    libfluxboxlook/fluxbox_palette.cpp
    libfluxboxlook/fluxbox_window_decorator.cpp
  PLUGIN_SOURCE libfluxboxlook/fluxbox_look_plugin.cpp
  HEADERS
    libfluxboxlook/fluxbox_look.hpp
  PRIVATE_HEADERS
    libfluxboxlook/private/fluxbox_colors.hpp
    libfluxboxlook/private/fluxbox_control_look.hpp
    libfluxboxlook/private/fluxbox_drawing.hpp
    libfluxboxlook/private/fluxbox_window_decorator.hpp
  UNIT_TESTS
    libfluxboxlook/fluxbox_colors.test.cpp
  FUZZ_TARGETS
    libfluxboxlook/fluxbox_control_look.fuzz.cpp
    libfluxboxlook/fluxbox_window_decorator.fuzz.cpp)
