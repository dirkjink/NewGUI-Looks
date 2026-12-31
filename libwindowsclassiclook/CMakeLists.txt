# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libwindowsclassiclook/libwindowsclassiclook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libwindowsclassiclook VERSION 0.1.0
  DESCRIPTION "The classic look of Windows for NewGUI"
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

add_look_package(windowsclassic
  PLUGIN_NAME windows-classic
  SOURCES
    libwindowsclassiclook/windows_classic_colors.cpp
    libwindowsclassiclook/windows_classic_control_look.cpp
    libwindowsclassiclook/windows_classic_control_look_containers.cpp
    libwindowsclassiclook/windows_classic_control_look_lists.cpp
    libwindowsclassiclook/windows_classic_drawing.cpp
    libwindowsclassiclook/windows_classic_palette.cpp
    libwindowsclassiclook/windows_classic_window_decorator.cpp
  PLUGIN_SOURCE libwindowsclassiclook/windows_classic_look_plugin.cpp
  HEADERS
    libwindowsclassiclook/windows_classic_look.hpp
  PRIVATE_HEADERS
    libwindowsclassiclook/private/windows_classic_colors.hpp
    libwindowsclassiclook/private/windows_classic_control_look.hpp
    libwindowsclassiclook/private/windows_classic_drawing.hpp
    libwindowsclassiclook/private/windows_classic_window_decorator.hpp
  UNIT_TESTS
    libwindowsclassiclook/windows_classic_colors.test.cpp
  FUZZ_TARGETS
    libwindowsclassiclook/windows_classic_control_look.fuzz.cpp
    libwindowsclassiclook/windows_classic_window_decorator.fuzz.cpp)
