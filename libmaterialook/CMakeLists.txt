# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libmaterialook/libmaterialook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libmaterialook VERSION 0.1.0
  DESCRIPTION "Materia, the look of the theme Materia, for NewGUI"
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

add_look_package(materia
  SOURCES
    libmaterialook/materia_colors.cpp
    libmaterialook/materia_control_look.cpp
    libmaterialook/materia_control_look_containers.cpp
    libmaterialook/materia_control_look_lists.cpp
    libmaterialook/materia_drawing.cpp
    libmaterialook/materia_palette.cpp
    libmaterialook/materia_window_decorator.cpp
  PLUGIN_SOURCE libmaterialook/materia_look_plugin.cpp
  HEADERS
    libmaterialook/materia_look.hpp
  PRIVATE_HEADERS
    libmaterialook/private/materia_colors.hpp
    libmaterialook/private/materia_control_look.hpp
    libmaterialook/private/materia_drawing.hpp
    libmaterialook/private/materia_window_decorator.hpp
  UNIT_TESTS
    libmaterialook/materia_colors.test.cpp
  FUZZ_TARGETS
    libmaterialook/materia_control_look.fuzz.cpp
    libmaterialook/materia_window_decorator.fuzz.cpp)
