# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Functional tests: build in-tree (via add_subdirectory) or standalone against
# an installed libxfcelook, liblookcommon and NewGUI with its test kit and Skia:
#   cmake -S libxfcelook/tests -B build/tests -DCMAKE_PREFIX_PATH=<install-prefix>
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(libxfcelook-tests LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
# In-tree the alias already exists; standalone it comes from the package.
if(NOT TARGET xfcelook::xfcelook)
  find_package(libxfcelook 0.1 CONFIG REQUIRED)
endif()
# What the tests of all looks share (liblookcommon)
if(NOT TARGET lookcommon::test_helpers)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()

find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

# libxfcelook-tests.<group>: GoogleTest with NewGUI's test kit; Skia renders
# the look, as in an application.
foreach(group IN ITEMS look window plugin)
  add_executable(libxfcelook-tests.${group} ${group}/driver.cpp)
  target_link_libraries(libxfcelook-tests.${group} PRIVATE
    xfcelook::xfcelook lookcommon::test_helpers ngui::testkit_main)
  gtest_discover_tests(libxfcelook-tests.${group}
    TEST_PREFIX libxfcelook-tests.${group}. PROPERTIES TIMEOUT 120)
endforeach()
target_compile_definitions(libxfcelook-tests.plugin PRIVATE
  LIBXFCELOOK_TEST_PLUGIN="$<TARGET_FILE:xfcelook::plugin>")
if(TARGET libxfcelook_plugin)
  add_dependencies(libxfcelook-tests.plugin libxfcelook_plugin)
endif()
