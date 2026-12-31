# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libplan9look/libplan9look/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libplan9look VERSION 0.1.0
  DESCRIPTION "The look of Plan 9 for NewGUI"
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

add_look_package(plan9
  SOURCES
    libplan9look/plan9_colors.cpp
    libplan9look/plan9_control_look.cpp
    libplan9look/plan9_control_look_containers.cpp
    libplan9look/plan9_control_look_lists.cpp
    libplan9look/plan9_drawing.cpp
    libplan9look/plan9_palette.cpp
    libplan9look/plan9_window_decorator.cpp
  PLUGIN_SOURCE libplan9look/plan9_look_plugin.cpp
  HEADERS
    libplan9look/plan9_look.hpp
  PRIVATE_HEADERS
    libplan9look/private/plan9_colors.hpp
    libplan9look/private/plan9_control_look.hpp
    libplan9look/private/plan9_drawing.hpp
    libplan9look/private/plan9_window_decorator.hpp
  UNIT_TESTS
    libplan9look/plan9_colors.test.cpp
  FUZZ_TARGETS
    libplan9look/plan9_control_look.fuzz.cpp
    libplan9look/plan9_window_decorator.fuzz.cpp)
