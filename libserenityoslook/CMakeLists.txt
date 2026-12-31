# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libserenityoslook/libserenityoslook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libserenityoslook VERSION 0.1.0
  DESCRIPTION "The look of SerenityOS for NewGUI"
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

add_look_package(serenityos
  SOURCES
    libserenityoslook/serenityos_colors.cpp
    libserenityoslook/serenityos_control_look.cpp
    libserenityoslook/serenityos_control_look_containers.cpp
    libserenityoslook/serenityos_control_look_lists.cpp
    libserenityoslook/serenityos_drawing.cpp
    libserenityoslook/serenityos_palette.cpp
    libserenityoslook/serenityos_window_decorator.cpp
  PLUGIN_SOURCE libserenityoslook/serenityos_look_plugin.cpp
  HEADERS
    libserenityoslook/serenityos_look.hpp
  PRIVATE_HEADERS
    libserenityoslook/private/serenityos_colors.hpp
    libserenityoslook/private/serenityos_control_look.hpp
    libserenityoslook/private/serenityos_drawing.hpp
    libserenityoslook/private/serenityos_window_decorator.hpp
  UNIT_TESTS
    libserenityoslook/serenityos_colors.test.cpp
  FUZZ_TARGETS
    libserenityoslook/serenityos_control_look.fuzz.cpp
    libserenityoslook/serenityos_window_decorator.fuzz.cpp)
