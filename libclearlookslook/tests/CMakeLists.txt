# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Functional tests: build in-tree (via add_subdirectory) or standalone against
# an installed libclearlookslook, liblookcommon and NewGUI with its test kit and Skia:
#   cmake -S libclearlookslook/tests -B build/tests -DCMAKE_PREFIX_PATH=<install-prefix>
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(libclearlookslook-tests LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
# In-tree the alias already exists; standalone it comes from the package.
if(NOT TARGET clearlookslook::clearlookslook)
  find_package(libclearlookslook 0.1 CONFIG REQUIRED)
endif()
# What the tests of all looks share (liblookcommon)
if(NOT TARGET lookcommon::test_helpers)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()

find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

# libclearlookslook-tests.<group>: GoogleTest with NewGUI's test kit; Skia renders
# the look, as in an application.
foreach(group IN ITEMS look window plugin)
  add_executable(libclearlookslook-tests.${group} ${group}/driver.cpp)
  target_link_libraries(libclearlookslook-tests.${group} PRIVATE
    clearlookslook::clearlookslook lookcommon::test_helpers ngui::testkit_main)
  gtest_discover_tests(libclearlookslook-tests.${group}
    TEST_PREFIX libclearlookslook-tests.${group}. PROPERTIES TIMEOUT 120)
endforeach()
target_compile_definitions(libclearlookslook-tests.plugin PRIVATE
  LIBCLEARLOOKSLOOK_TEST_PLUGIN="$<TARGET_FILE:clearlookslook::plugin>")
if(TARGET libclearlookslook_plugin)
  add_dependencies(libclearlookslook-tests.plugin libclearlookslook_plugin)
endif()
