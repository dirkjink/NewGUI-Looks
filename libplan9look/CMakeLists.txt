# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libplan9look/libplan9look/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libplan9look VERSION 0.1.0
  DESCRIPTION "The look of Plan 9 for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libplan9look in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBPLAN9LOOK_BUILD_TESTS "Build libplan9look unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBPLAN9LOOK_BUILD_API_DOCS "Add the target libplan9look_api_docs (requires Doxygen)" OFF)
option(LIBPLAN9LOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBPLAN9LOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBPLAN9LOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
endif()

include(GenerateExportHeader)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# NewGUI's core: a look draws only through the canvas, palette and text system
# it is handed, so it needs no backend and no platform. In the workspace the
# target exists already; otherwise it comes from an installed NewGUI.
if(NOT TARGET ngui::ngui)
  find_package(libngui 0.1 CONFIG REQUIRED)
endif()

# --- Version compatibility ------------------------------------------------------
# Semantic versioning: a new major version may break the API and ABI, and so
# may every new minor version while the major version is 0. The soname and
# the installed package's compatibility follow that: libplan9look.so.0.1 and
# SameMinorVersion during 0.x, libplan9look.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libplan9look_soversion 0.${PROJECT_VERSION_MINOR})
  set(libplan9look_compatibility SameMinorVersion)
else()
  set(libplan9look_soversion ${PROJECT_VERSION_MAJOR})
  set(libplan9look_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libplan9look.a / libplan9look.so, imported as plan9look::plan9look.
add_library(libplan9look)
add_library(plan9look::plan9look ALIAS libplan9look)
set_target_properties(libplan9look PROPERTIES
  OUTPUT_NAME               plan9look
  EXPORT_NAME               plan9look
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libplan9lookd.a next to libplan9look.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libplan9look_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libplan9look/...> prefix.
generate_export_header(libplan9look
  BASE_NAME        libplan9look
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libplan9look/export.hpp)
configure_file(libplan9look/version.hpp.in ${PROJECT_BINARY_DIR}/libplan9look/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libplan9look_sources
  libplan9look/plan9_colors.cpp
  libplan9look/plan9_control_look.cpp
  libplan9look/plan9_control_look_containers.cpp
  libplan9look/plan9_control_look_lists.cpp
  libplan9look/plan9_drawing.cpp
  libplan9look/plan9_palette.cpp
  libplan9look/plan9_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libplan9look
  PRIVATE
    ${libplan9look_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libplan9look/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libplan9look/plan9_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libplan9look/export.hpp
      ${PROJECT_BINARY_DIR}/libplan9look/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libplan9look/private/plan9_colors.hpp
      libplan9look/private/plan9_control_look.hpp
      libplan9look/private/plan9_drawing.hpp
      libplan9look/private/plan9_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libplan9look PUBLIC cxx_std_23)
target_link_libraries(libplan9look PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libplan9look PUBLIC LIBPLAN9LOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-plan9.so. It compiles the look's sources itself, since a shared
# libplan9look exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libplan9look_plugin MODULE libplan9look/plan9_look_plugin.cpp ${libplan9look_sources})
add_library(plan9look::plugin ALIAS libplan9look_plugin)
generate_export_header(libplan9look_plugin
  BASE_NAME        libplan9look_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libplan9look/private/plugin_export.hpp)
set_target_properties(libplan9look_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-plan9
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libplan9look_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libplan9look_plugin PRIVATE LIBPLAN9LOOK_STATIC_DEFINE)
target_compile_features(libplan9look_plugin PRIVATE cxx_std_23)
target_link_libraries(libplan9look_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libplan9look_type libplan9look TYPE)
if(BUILD_TESTING AND LIBPLAN9LOOK_BUILD_TESTS AND libplan9look_type STREQUAL "STATIC_LIBRARY")
  set(libplan9look_unit_tests ON)
else()
  set(libplan9look_unit_tests OFF)
endif()

# libplan9look_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libplan9look/plan9_colors.test.cpp -> target libplan9look.plan9_colors.test
function(libplan9look_add_unit_test source)
  if(NOT libplan9look_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libplan9look)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libplan9look_add_unit_test(libplan9look/plan9_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBPLAN9LOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libplan9look/plan9_control_look.fuzz.cpp -> target
# libplan9look.plan9_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBPLAN9LOOK_FUZZING OR libplan9look_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libplan9look_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBPLAN9LOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libplan9look lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libplan9look_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libplan9look lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libplan9look_add_fuzz_target(libplan9look/plan9_control_look.fuzz.cpp)
libplan9look_add_fuzz_target(libplan9look/plan9_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBPLAN9LOOK_BUILD_API_DOCS)
  include(cmake/libplan9look-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libplan9look libplan9look_plugin EXPORT libplan9look-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libplan9look-targets
  NAMESPACE   plan9look::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libplan9look)
configure_package_config_file(cmake/libplan9look-config.cmake.in
  ${PROJECT_BINARY_DIR}/libplan9look-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libplan9look)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libplan9look-config-version.cmake
  COMPATIBILITY ${libplan9look_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libplan9look-config.cmake
    ${PROJECT_BINARY_DIR}/libplan9look-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libplan9look)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libplan9look)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBPLAN9LOOK_BUILD_TESTS)
  if(NOT libplan9look_unit_tests)
    message(STATUS "libplan9look: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
