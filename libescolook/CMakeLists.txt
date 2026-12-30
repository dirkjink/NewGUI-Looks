# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libescolook/libescolook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libescolook VERSION 0.1.0
  DESCRIPTION "The look Esco for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libescolook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBESCOLOOK_BUILD_TESTS "Build libescolook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBESCOLOOK_BUILD_API_DOCS "Add the target libescolook_api_docs (requires Doxygen)" OFF)
option(LIBESCOLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBESCOLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBESCOLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libescolook.so.0.1 and
# SameMinorVersion during 0.x, libescolook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libescolook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libescolook_compatibility SameMinorVersion)
else()
  set(libescolook_soversion ${PROJECT_VERSION_MAJOR})
  set(libescolook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libescolook.a / libescolook.so, imported as escolook::escolook.
add_library(libescolook)
add_library(escolook::escolook ALIAS libescolook)
set_target_properties(libescolook PROPERTIES
  OUTPUT_NAME               escolook
  EXPORT_NAME               escolook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libescolookd.a next to libescolook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libescolook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libescolook/...> prefix.
generate_export_header(libescolook
  BASE_NAME        libescolook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libescolook/export.hpp)
configure_file(libescolook/version.hpp.in ${PROJECT_BINARY_DIR}/libescolook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libescolook_sources
  libescolook/esco_colors.cpp
  libescolook/esco_control_look.cpp
  libescolook/esco_control_look_containers.cpp
  libescolook/esco_control_look_lists.cpp
  libescolook/esco_drawing.cpp
  libescolook/esco_palette.cpp
  libescolook/esco_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libescolook
  PRIVATE
    ${libescolook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libescolook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libescolook/esco_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libescolook/export.hpp
      ${PROJECT_BINARY_DIR}/libescolook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libescolook/private/esco_colors.hpp
      libescolook/private/esco_control_look.hpp
      libescolook/private/esco_drawing.hpp
      libescolook/private/esco_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libescolook PUBLIC cxx_std_23)
target_link_libraries(libescolook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libescolook PUBLIC LIBESCOLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-esco.so. It compiles the look's sources itself, since a shared
# libescolook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libescolook_plugin MODULE libescolook/esco_look_plugin.cpp ${libescolook_sources})
add_library(escolook::plugin ALIAS libescolook_plugin)
generate_export_header(libescolook_plugin
  BASE_NAME        libescolook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libescolook/private/plugin_export.hpp)
set_target_properties(libescolook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-esco
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libescolook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libescolook_plugin PRIVATE LIBESCOLOOK_STATIC_DEFINE)
target_compile_features(libescolook_plugin PRIVATE cxx_std_23)
target_link_libraries(libescolook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libescolook_type libescolook TYPE)
if(BUILD_TESTING AND LIBESCOLOOK_BUILD_TESTS AND libescolook_type STREQUAL "STATIC_LIBRARY")
  set(libescolook_unit_tests ON)
else()
  set(libescolook_unit_tests OFF)
endif()

# libescolook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libescolook/esco_colors.test.cpp -> target libescolook.esco_colors.test
function(libescolook_add_unit_test source)
  if(NOT libescolook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libescolook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libescolook_add_unit_test(libescolook/esco_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBESCOLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libescolook/esco_control_look.fuzz.cpp -> target
# libescolook.esco_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBESCOLOOK_FUZZING OR libescolook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libescolook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBESCOLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libescolook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libescolook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libescolook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libescolook_add_fuzz_target(libescolook/esco_control_look.fuzz.cpp)
libescolook_add_fuzz_target(libescolook/esco_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBESCOLOOK_BUILD_API_DOCS)
  include(cmake/libescolook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libescolook libescolook_plugin EXPORT libescolook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libescolook-targets
  NAMESPACE   escolook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libescolook)
configure_package_config_file(cmake/libescolook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libescolook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libescolook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libescolook-config-version.cmake
  COMPATIBILITY ${libescolook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libescolook-config.cmake
    ${PROJECT_BINARY_DIR}/libescolook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libescolook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libescolook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBESCOLOOK_BUILD_TESTS)
  if(NOT libescolook_unit_tests)
    message(STATUS "libescolook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
