# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Functional tests: build in-tree (via add_subdirectory) or standalone against
# an installed libjugendstillook, liblookcommon and NewGUI with its test kit and Skia:
#   cmake -S libjugendstillook/tests -B build/tests -DCMAKE_PREFIX_PATH=<install-prefix>
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(libjugendstillook-tests LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
# In-tree the alias already exists; standalone it comes from the package.
if(NOT TARGET jugendstillook::jugendstillook)
  find_package(libjugendstillook 0.1 CONFIG REQUIRED)
endif()
# What the tests of all looks share (liblookcommon), add_look_tests() included
if(NOT TARGET lookcommon::test_helpers)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()

# libjugendstillook-tests.<group> for each <group>/driver.cpp
add_look_tests(jugendstil look window tree plugin)
target_include_directories(libjugendstillook-tests.tree PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
# Contrast checks use the color helpers directly, including in shared builds.
target_link_libraries(libjugendstillook-tests.look PRIVATE lookcommon::lookcommon)

# Exercise both font files, HarfBuzz and fallback when the host builds
# NewGUI's optional text library. The plugin itself only needs ngui::ngui.
if(TARGET ngui::text)
  add_look_tests(jugendstil fonts)
  target_link_libraries(libjugendstillook-tests.fonts PRIVATE ngui::text)
endif()
