# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Functional tests: build in-tree (via add_subdirectory) or standalone against
# an installed libcruxlook, liblookcommon and NewGUI with its test kit and Skia:
#   cmake -S libcruxlook/tests -B build/tests -DCMAKE_PREFIX_PATH=<install-prefix>
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(libcruxlook-tests LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
# In-tree the alias already exists; standalone it comes from the package.
if(NOT TARGET cruxlook::cruxlook)
  find_package(libcruxlook 0.1 CONFIG REQUIRED)
endif()
# What the tests of all looks share (liblookcommon)
if(NOT TARGET lookcommon::test_helpers)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()

find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

# libcruxlook-tests.<group>: GoogleTest with NewGUI's test kit; Skia renders
# the look, as in an application.
foreach(group IN ITEMS look window plugin)
  add_executable(libcruxlook-tests.${group} ${group}/driver.cpp)
  target_link_libraries(libcruxlook-tests.${group} PRIVATE
    cruxlook::cruxlook lookcommon::test_helpers ngui::testkit_main)
  gtest_discover_tests(libcruxlook-tests.${group}
    TEST_PREFIX libcruxlook-tests.${group}. PROPERTIES TIMEOUT 120)
endforeach()
target_compile_definitions(libcruxlook-tests.plugin PRIVATE
  LIBCRUXLOOK_TEST_PLUGIN="$<TARGET_FILE:cruxlook::plugin>")
if(TARGET libcruxlook_plugin)
  add_dependencies(libcruxlook-tests.plugin libcruxlook_plugin)
endif()
