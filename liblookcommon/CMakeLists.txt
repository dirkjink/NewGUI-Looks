# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop the generated header (version.hpp)
# right next to the real ones in liblookcommon/liblookcommon/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(liblookcommon VERSION 0.1.0
  DESCRIPTION "What the look packages of NewGUI-Looks share; internal to them"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling liblookcommon in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBLOOKCOMMON_BUILD_TESTS "Build liblookcommon unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
# Off for whoever only links a look: the test libraries need NewGUI's test kit.
option(LIBLOOKCOMMON_BUILD_TEST_LIBRARIES "Build the libraries the looks' tests and fuzz targets link" ON)
option(LIBLOOKCOMMON_BUILD_API_DOCS "Add the target liblookcommon_api_docs (requires Doxygen)" OFF)
if(BUILD_TESTING AND LIBLOOKCOMMON_BUILD_TESTS AND NOT LIBLOOKCOMMON_BUILD_TEST_LIBRARIES)
  message(FATAL_ERROR "LIBLOOKCOMMON_BUILD_TESTS needs LIBLOOKCOMMON_BUILD_TEST_LIBRARIES")
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# add_look_package() and add_look_tests(), which build the look packages. Here
# for the workspace; an installed liblookcommon brings them with its package
# configuration.
include(cmake/liblookcommon-look-package.cmake)

# NewGUI's core, and of its test kit the header <libngui/test/look_calls.hpp>:
# an installed NewGUI has it only when built with LIBNGUI_BUILD_TESTKIT, and
# only the test libraries need it. The test helpers need the test kit itself
# and Skia.
if(NOT TARGET ngui::ngui)
  find_package(libngui 0.1 CONFIG REQUIRED)
endif()

# --- Version compatibility ------------------------------------------------------
# Semantic versioning: a new major version may break the API, and so may every
# new minor version while the major version is 0. The installed package's
# compatibility follows that: SameMinorVersion during 0.x, SameMajorVersion
# from 1.0 on (CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(liblookcommon_compatibility SameMinorVersion)
else()
  set(liblookcommon_compatibility SameMajorVersion)
endif()

# --- Library targets ----------------------------------------------------------
# Always static, unlike CMK-8: internal to this repository, the libraries need
# no stable ABI and no exports, and each look's plugin stays a single file.
# - liblookcommon (lookcommon::lookcommon), what the looks draw with. It gets
#   into shared libraries and plugins, hence position independent;
# and with LIBLOOKCOMMON_BUILD_TEST_LIBRARIES, for the looks' tests and never
# linked into a look:
# - liblookcommon_testing (lookcommon::testing), the fuzz drivers;
# - liblookcommon_test_helpers (lookcommon::test_helpers), what the functional
#   tests share. Apart, because the fuzz targets need neither GoogleTest nor
#   Skia; only there with a NewGUI that has its test kit and Skia;
# - liblookcommon_fuzz_main (lookcommon::fuzz_main), the main() that replays a
#   fuzz target's corpus in place of libFuzzer. Apart, because libFuzzer brings
#   a main() of its own.
configure_file(liblookcommon/version.hpp.in ${PROJECT_BINARY_DIR}/liblookcommon/version.hpp @ONLY)

add_library(liblookcommon STATIC)
add_library(lookcommon::lookcommon ALIAS liblookcommon)
set_target_properties(liblookcommon PROPERTIES
  OUTPUT_NAME               lookcommon
  EXPORT_NAME               lookcommon
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other.
  DEBUG_POSTFIX             d
  POSITION_INDEPENDENT_CODE ON
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_sources(liblookcommon
  PRIVATE
    liblookcommon/arrows.cpp
    liblookcommon/colors.cpp
    liblookcommon/drawing.cpp
    liblookcommon/hash_marks.cpp
    liblookcommon/shadow.cpp
    liblookcommon/themed_control_look.cpp
    liblookcommon/window_frame.cpp
  # Public API. Base dir is the package root, so the include path is
  # <liblookcommon/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      liblookcommon/arrows.hpp
      liblookcommon/colors.hpp
      liblookcommon/drawing.hpp
      liblookcommon/hash_marks.hpp
      liblookcommon/shadow.hpp
      liblookcommon/themed_control_look.hpp
      liblookcommon/window_frame.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/liblookcommon/version.hpp)
# NewGUI's headers use C++23, and the public headers include them.
target_compile_features(liblookcommon PUBLIC cxx_std_23)
target_link_libraries(liblookcommon PUBLIC ngui::ngui)

set(liblookcommon_installed_targets liblookcommon)
if(LIBLOOKCOMMON_BUILD_TEST_LIBRARIES)
  add_library(liblookcommon_testing STATIC)
  add_library(lookcommon::testing ALIAS liblookcommon_testing)
  set_target_properties(liblookcommon_testing PROPERTIES
    OUTPUT_NAME               lookcommon_testing
    EXPORT_NAME               testing
    DEBUG_POSTFIX             d
    CXX_VISIBILITY_PRESET     hidden
    VISIBILITY_INLINES_HIDDEN ON)
  target_sources(liblookcommon_testing
    PRIVATE
      liblookcommon/testing/control_look_fuzzer.cpp
      liblookcommon/testing/window_decorator_fuzzer.cpp
    PUBLIC FILE_SET HEADERS
      BASE_DIRS ${PROJECT_SOURCE_DIR}
      FILES
        liblookcommon/testing/control_look_fuzzer.hpp
        liblookcommon/testing/window_decorator_fuzzer.hpp
    # Internal headers: usable while building, never installed.
    PRIVATE FILE_SET private TYPE HEADERS
      BASE_DIRS ${PROJECT_SOURCE_DIR}
      FILES
        liblookcommon/testing/private/check.hpp
        liblookcommon/testing/private/fuzz_input.hpp)
  target_compile_features(liblookcommon_testing PUBLIC cxx_std_23)
  target_link_libraries(liblookcommon_testing PUBLIC ngui::ngui)

  add_library(liblookcommon_fuzz_main STATIC liblookcommon/testing/regression_main.cpp)
  add_library(lookcommon::fuzz_main ALIAS liblookcommon_fuzz_main)
  set_target_properties(liblookcommon_fuzz_main PROPERTIES
    OUTPUT_NAME               lookcommon_fuzz_main
    EXPORT_NAME               fuzz_main
    DEBUG_POSTFIX             d
    CXX_VISIBILITY_PRESET     hidden
    VISIBILITY_INLINES_HIDDEN ON)
  target_compile_features(liblookcommon_fuzz_main PRIVATE cxx_std_23)

  list(APPEND liblookcommon_installed_targets liblookcommon_testing liblookcommon_fuzz_main)
  if(TARGET ngui::testkit_main AND TARGET ngui::skia)
    # ngui::testkit_main needs it, but does not make it visible here
    find_package(GTest CONFIG REQUIRED)
    add_library(liblookcommon_test_helpers STATIC)
    add_library(lookcommon::test_helpers ALIAS liblookcommon_test_helpers)
    set_target_properties(liblookcommon_test_helpers PROPERTIES
      OUTPUT_NAME               lookcommon_test_helpers
      EXPORT_NAME               test_helpers
      DEBUG_POSTFIX             d
      CXX_VISIBILITY_PRESET     hidden
      VISIBILITY_INLINES_HIDDEN ON)
    target_sources(liblookcommon_test_helpers
      PRIVATE
        liblookcommon/testing/controls.cpp
        liblookcommon/testing/frame_checks.cpp
        liblookcommon/testing/frames.cpp
        liblookcommon/testing/look_checks.cpp
        liblookcommon/testing/pixels.cpp
      PUBLIC FILE_SET HEADERS
        BASE_DIRS ${PROJECT_SOURCE_DIR}
        FILES
          liblookcommon/testing/controls.hpp
          liblookcommon/testing/empty_look.hpp
          liblookcommon/testing/frame_checks.hpp
          liblookcommon/testing/frames.hpp
          liblookcommon/testing/look_checks.hpp
          liblookcommon/testing/pixels.hpp
          liblookcommon/testing/text_systems.hpp
      PRIVATE FILE_SET private TYPE HEADERS
        BASE_DIRS ${PROJECT_SOURCE_DIR}
        FILES
          liblookcommon/testing/private/render.hpp)
    target_compile_features(liblookcommon_test_helpers PUBLIC cxx_std_23)
    target_link_libraries(liblookcommon_test_helpers
      PUBLIC ngui::testkit GTest::gtest
      PRIVATE ngui::skia)
    list(APPEND liblookcommon_installed_targets liblookcommon_test_helpers)
  endif()
endif()

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. The libraries
# are always static, so they run in shared configurations too.
# liblookcommon_add_unit_test(<source>): <source> is relative to the calling
# directory. liblookcommon/testing/fuzz_input.test.cpp -> target
# liblookcommon.testing.fuzz_input.test
function(liblookcommon_add_unit_test source)
  if(NOT BUILD_TESTING OR NOT LIBLOOKCOMMON_BUILD_TESTS)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE liblookcommon_testing)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

liblookcommon_add_unit_test(liblookcommon/testing/fuzz_input.test.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBLOOKCOMMON_BUILD_API_DOCS)
  include(cmake/liblookcommon-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
install(TARGETS ${liblookcommon_installed_targets} EXPORT liblookcommon-targets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT liblookcommon-targets
  NAMESPACE   lookcommon::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/liblookcommon)
configure_package_config_file(cmake/liblookcommon-config.cmake.in
  ${PROJECT_BINARY_DIR}/liblookcommon-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/liblookcommon)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/liblookcommon-config-version.cmake
  COMPATIBILITY ${liblookcommon_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/liblookcommon-config.cmake
    ${PROJECT_BINARY_DIR}/liblookcommon-config-version.cmake
    cmake/liblookcommon-look-package.cmake
    cmake/look-config.cmake.in
    cmake/look-version.hpp.in
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/liblookcommon)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/liblookcommon)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBLOOKCOMMON_BUILD_TESTS)
  add_subdirectory(tests)
endif()
