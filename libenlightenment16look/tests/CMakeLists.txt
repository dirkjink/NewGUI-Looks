# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Functional tests: build in-tree (via add_subdirectory) or standalone against
# an installed libenlightenment16look, liblookcommon and NewGUI with its test kit and Skia:
#   cmake -S libenlightenment16look/tests -B build/tests -DCMAKE_PREFIX_PATH=<install-prefix>
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(libenlightenment16look-tests LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
# In-tree the alias already exists; standalone it comes from the package.
if(NOT TARGET enlightenment16look::enlightenment16look)
  find_package(libenlightenment16look 0.1 CONFIG REQUIRED)
endif()
# What the tests of all looks share (liblookcommon), add_look_tests() included
if(NOT TARGET lookcommon::test_helpers)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()

# libenlightenment16look-tests.<group> for each <group>/driver.cpp
add_look_tests(enlightenment16 look window plugin)
