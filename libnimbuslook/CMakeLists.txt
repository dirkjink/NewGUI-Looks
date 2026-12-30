# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libnimbuslook/libnimbuslook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libnimbuslook VERSION 0.1.0
  DESCRIPTION "The look Nimbus of Java for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libnimbuslook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBNIMBUSLOOK_BUILD_TESTS "Build libnimbuslook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBNIMBUSLOOK_BUILD_API_DOCS "Add the target libnimbuslook_api_docs (requires Doxygen)" OFF)
option(LIBNIMBUSLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBNIMBUSLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBNIMBUSLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libnimbuslook.so.0.1 and
# SameMinorVersion during 0.x, libnimbuslook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libnimbuslook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libnimbuslook_compatibility SameMinorVersion)
else()
  set(libnimbuslook_soversion ${PROJECT_VERSION_MAJOR})
  set(libnimbuslook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libnimbuslook.a / libnimbuslook.so, imported as nimbuslook::nimbuslook.
add_library(libnimbuslook)
add_library(nimbuslook::nimbuslook ALIAS libnimbuslook)
set_target_properties(libnimbuslook PROPERTIES
  OUTPUT_NAME               nimbuslook
  EXPORT_NAME               nimbuslook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libnimbuslookd.a next to libnimbuslook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libnimbuslook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libnimbuslook/...> prefix.
generate_export_header(libnimbuslook
  BASE_NAME        libnimbuslook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libnimbuslook/export.hpp)
configure_file(libnimbuslook/version.hpp.in ${PROJECT_BINARY_DIR}/libnimbuslook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libnimbuslook_sources
  libnimbuslook/nimbus_colors.cpp
  libnimbuslook/nimbus_control_look.cpp
  libnimbuslook/nimbus_control_look_containers.cpp
  libnimbuslook/nimbus_control_look_lists.cpp
  libnimbuslook/nimbus_drawing.cpp
  libnimbuslook/nimbus_palette.cpp
  libnimbuslook/nimbus_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libnimbuslook
  PRIVATE
    ${libnimbuslook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libnimbuslook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libnimbuslook/nimbus_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libnimbuslook/export.hpp
      ${PROJECT_BINARY_DIR}/libnimbuslook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libnimbuslook/private/nimbus_colors.hpp
      libnimbuslook/private/nimbus_control_look.hpp
      libnimbuslook/private/nimbus_drawing.hpp
      libnimbuslook/private/nimbus_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libnimbuslook PUBLIC cxx_std_23)
target_link_libraries(libnimbuslook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libnimbuslook PUBLIC LIBNIMBUSLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-nimbus.so. It compiles the look's sources itself, since a shared
# libnimbuslook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libnimbuslook_plugin MODULE libnimbuslook/nimbus_look_plugin.cpp ${libnimbuslook_sources})
add_library(nimbuslook::plugin ALIAS libnimbuslook_plugin)
generate_export_header(libnimbuslook_plugin
  BASE_NAME        libnimbuslook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libnimbuslook/private/plugin_export.hpp)
set_target_properties(libnimbuslook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-nimbus
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libnimbuslook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libnimbuslook_plugin PRIVATE LIBNIMBUSLOOK_STATIC_DEFINE)
target_compile_features(libnimbuslook_plugin PRIVATE cxx_std_23)
target_link_libraries(libnimbuslook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libnimbuslook_type libnimbuslook TYPE)
if(BUILD_TESTING AND LIBNIMBUSLOOK_BUILD_TESTS AND libnimbuslook_type STREQUAL "STATIC_LIBRARY")
  set(libnimbuslook_unit_tests ON)
else()
  set(libnimbuslook_unit_tests OFF)
endif()

# libnimbuslook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libnimbuslook/nimbus_colors.test.cpp -> target libnimbuslook.nimbus_colors.test
function(libnimbuslook_add_unit_test source)
  if(NOT libnimbuslook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libnimbuslook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libnimbuslook_add_unit_test(libnimbuslook/nimbus_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBNIMBUSLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libnimbuslook/nimbus_control_look.fuzz.cpp -> target
# libnimbuslook.nimbus_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBNIMBUSLOOK_FUZZING OR libnimbuslook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libnimbuslook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBNIMBUSLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libnimbuslook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libnimbuslook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libnimbuslook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libnimbuslook_add_fuzz_target(libnimbuslook/nimbus_control_look.fuzz.cpp)
libnimbuslook_add_fuzz_target(libnimbuslook/nimbus_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBNIMBUSLOOK_BUILD_API_DOCS)
  include(cmake/libnimbuslook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libnimbuslook libnimbuslook_plugin EXPORT libnimbuslook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libnimbuslook-targets
  NAMESPACE   nimbuslook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libnimbuslook)
configure_package_config_file(cmake/libnimbuslook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libnimbuslook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libnimbuslook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libnimbuslook-config-version.cmake
  COMPATIBILITY ${libnimbuslook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libnimbuslook-config.cmake
    ${PROJECT_BINARY_DIR}/libnimbuslook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libnimbuslook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libnimbuslook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBNIMBUSLOOK_BUILD_TESTS)
  if(NOT libnimbuslook_unit_tests)
    message(STATUS "libnimbuslook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
