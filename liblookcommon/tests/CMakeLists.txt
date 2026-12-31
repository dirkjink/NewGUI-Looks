# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Functional tests: build in-tree (via add_subdirectory) or standalone against
# an installed liblookcommon and NewGUI with its test kit and Skia:
#   cmake -S liblookcommon/tests -B build/tests -DCMAKE_PREFIX_PATH=<install-prefix>
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(liblookcommon-tests LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
# In-tree the alias already exists; standalone it comes from the package.
if(NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()

find_package(GTest CONFIG REQUIRED)
include(GoogleTest)
# DISCOVERY_TIMEOUT below: the build runs each program to list its tests. The
# default limit of 5 s is too short for the sanitizers on a busy CI runner.

# liblookcommon-tests.fuzz: the fuzz drivers on a look of NewGUI's own.
add_executable(liblookcommon-tests.fuzz fuzz/driver.cpp)
target_link_libraries(liblookcommon-tests.fuzz PRIVATE lookcommon::testing ngui::testkit_main)
gtest_discover_tests(liblookcommon-tests.fuzz
  TEST_PREFIX liblookcommon-tests.fuzz.
  DISCOVERY_TIMEOUT 60 PROPERTIES TIMEOUT 120)

# liblookcommon-tests.helpers: the helpers of the looks' tests.
add_executable(liblookcommon-tests.helpers helpers/driver.cpp)
target_link_libraries(liblookcommon-tests.helpers PRIVATE
  lookcommon::test_helpers ngui::testkit_main)
gtest_discover_tests(liblookcommon-tests.helpers
  TEST_PREFIX liblookcommon-tests.helpers.
  DISCOVERY_TIMEOUT 60 PROPERTIES TIMEOUT 120)

# liblookcommon-tests.drawing: what the looks draw with.
add_executable(liblookcommon-tests.drawing drawing/driver.cpp)
target_link_libraries(liblookcommon-tests.drawing PRIVATE
  lookcommon::lookcommon lookcommon::test_helpers ngui::testkit_main)
gtest_discover_tests(liblookcommon-tests.drawing
  TEST_PREFIX liblookcommon-tests.drawing.
  DISCOVERY_TIMEOUT 60 PROPERTIES TIMEOUT 120)

# liblookcommon-tests.frames: the base classes of the window frames.
add_executable(liblookcommon-tests.frames frames/driver.cpp)
target_link_libraries(liblookcommon-tests.frames PRIVATE
  lookcommon::lookcommon lookcommon::test_helpers ngui::testkit_main)
gtest_discover_tests(liblookcommon-tests.frames
  TEST_PREFIX liblookcommon-tests.frames.
  DISCOVERY_TIMEOUT 60 PROPERTIES TIMEOUT 120)

# liblookcommon-tests.controls: the base class of the control looks.
add_executable(liblookcommon-tests.controls controls/driver.cpp)
target_link_libraries(liblookcommon-tests.controls PRIVATE
  lookcommon::lookcommon lookcommon::test_helpers ngui::testkit_main)
gtest_discover_tests(liblookcommon-tests.controls
  TEST_PREFIX liblookcommon-tests.controls.
  DISCOVERY_TIMEOUT 60 PROPERTIES TIMEOUT 120)

# liblookcommon-tests.replay: lookcommon::fuzz_main in a program like a look's
# fuzz target, run with corpora written here.
add_executable(liblookcommon-tests.replay replay/driver.cpp)
target_link_libraries(liblookcommon-tests.replay PRIVATE lookcommon::fuzz_main)
target_compile_features(liblookcommon-tests.replay PRIVATE cxx_std_23)
set(corpora ${CMAKE_CURRENT_BINARY_DIR}/corpora)
file(WRITE ${corpora}/good/input "fine")
file(WRITE ${corpora}/bad/input "broken")
file(MAKE_DIRECTORY ${corpora}/empty)

# What is tested: the replay of a corpus whose inputs break no invariant.
# Success criteria: exit code 0.
# Why it matters: this is the regression run of every fuzz target of the looks.
add_test(NAME liblookcommon-tests.replay.good
  COMMAND liblookcommon-tests.replay ${corpora}/good)

# What is tested: the replay of a corpus with an input that breaks an invariant.
# Success criteria: the program fails.
# Why it matters: a fault that was found once and comes back must fail the test.
add_test(NAME liblookcommon-tests.replay.bad
  COMMAND liblookcommon-tests.replay ${corpora}/bad)

# What is tested: the replay of an empty corpus directory.
# Success criteria: the program fails.
# Why it matters: a corpus that got lost would otherwise replay nothing and pass.
add_test(NAME liblookcommon-tests.replay.empty
  COMMAND liblookcommon-tests.replay ${corpora}/empty)

# What is tested: the replay of a corpus directory that does not exist.
# Success criteria: the program fails.
# Why it matters: a renamed fuzz target would otherwise lose its corpus unseen.
add_test(NAME liblookcommon-tests.replay.missing
  COMMAND liblookcommon-tests.replay ${corpora}/missing)
set_tests_properties(liblookcommon-tests.replay.bad liblookcommon-tests.replay.empty
  liblookcommon-tests.replay.missing PROPERTIES WILL_FAIL ON)

# liblookcommon-tests.checks: what every look is checked with, on a look with
# faults.
add_executable(liblookcommon-tests.checks checks/driver.cpp)
target_link_libraries(liblookcommon-tests.checks PRIVATE
  lookcommon::lookcommon lookcommon::test_helpers ngui::testkit_main)
gtest_discover_tests(liblookcommon-tests.checks
  TEST_PREFIX liblookcommon-tests.checks.
  DISCOVERY_TIMEOUT 60 PROPERTIES TIMEOUT 120)
