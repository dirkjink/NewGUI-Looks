# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libelementarylook/libelementarylook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libelementarylook VERSION 0.1.0
  DESCRIPTION "elementary, the look of elementary OS, for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libelementarylook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBELEMENTARYLOOK_BUILD_TESTS "Build libelementarylook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBELEMENTARYLOOK_BUILD_API_DOCS "Add the target libelementarylook_api_docs (requires Doxygen)" OFF)
option(LIBELEMENTARYLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBELEMENTARYLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBELEMENTARYLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libelementarylook.so.0.1 and
# SameMinorVersion during 0.x, libelementarylook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libelementarylook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libelementarylook_compatibility SameMinorVersion)
else()
  set(libelementarylook_soversion ${PROJECT_VERSION_MAJOR})
  set(libelementarylook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libelementarylook.a / libelementarylook.so, imported as elementarylook::elementarylook.
add_library(libelementarylook)
add_library(elementarylook::elementarylook ALIAS libelementarylook)
set_target_properties(libelementarylook PROPERTIES
  OUTPUT_NAME               elementarylook
  EXPORT_NAME               elementarylook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libelementarylookd.a next to libelementarylook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libelementarylook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libelementarylook/...> prefix.
generate_export_header(libelementarylook
  BASE_NAME        libelementarylook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libelementarylook/export.hpp)
configure_file(libelementarylook/version.hpp.in ${PROJECT_BINARY_DIR}/libelementarylook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libelementarylook_sources
  libelementarylook/elementary_colors.cpp
  libelementarylook/elementary_control_look.cpp
  libelementarylook/elementary_control_look_containers.cpp
  libelementarylook/elementary_control_look_lists.cpp
  libelementarylook/elementary_drawing.cpp
  libelementarylook/elementary_palette.cpp
  libelementarylook/elementary_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libelementarylook
  PRIVATE
    ${libelementarylook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libelementarylook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libelementarylook/elementary_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libelementarylook/export.hpp
      ${PROJECT_BINARY_DIR}/libelementarylook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libelementarylook/private/elementary_colors.hpp
      libelementarylook/private/elementary_control_look.hpp
      libelementarylook/private/elementary_drawing.hpp
      libelementarylook/private/elementary_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libelementarylook PUBLIC cxx_std_23)
target_link_libraries(libelementarylook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libelementarylook PUBLIC LIBELEMENTARYLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-elementary.so. It compiles the look's sources itself, since a shared
# libelementarylook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libelementarylook_plugin MODULE libelementarylook/elementary_look_plugin.cpp ${libelementarylook_sources})
add_library(elementarylook::plugin ALIAS libelementarylook_plugin)
generate_export_header(libelementarylook_plugin
  BASE_NAME        libelementarylook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libelementarylook/private/plugin_export.hpp)
set_target_properties(libelementarylook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-elementary
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libelementarylook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libelementarylook_plugin PRIVATE LIBELEMENTARYLOOK_STATIC_DEFINE)
target_compile_features(libelementarylook_plugin PRIVATE cxx_std_23)
target_link_libraries(libelementarylook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libelementarylook_type libelementarylook TYPE)
if(BUILD_TESTING AND LIBELEMENTARYLOOK_BUILD_TESTS AND libelementarylook_type STREQUAL "STATIC_LIBRARY")
  set(libelementarylook_unit_tests ON)
else()
  set(libelementarylook_unit_tests OFF)
endif()

# libelementarylook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libelementarylook/elementary_colors.test.cpp -> target libelementarylook.elementary_colors.test
function(libelementarylook_add_unit_test source)
  if(NOT libelementarylook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libelementarylook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libelementarylook_add_unit_test(libelementarylook/elementary_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBELEMENTARYLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libelementarylook/elementary_control_look.fuzz.cpp -> target
# libelementarylook.elementary_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBELEMENTARYLOOK_FUZZING OR libelementarylook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libelementarylook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBELEMENTARYLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libelementarylook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libelementarylook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libelementarylook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libelementarylook_add_fuzz_target(libelementarylook/elementary_control_look.fuzz.cpp)
libelementarylook_add_fuzz_target(libelementarylook/elementary_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBELEMENTARYLOOK_BUILD_API_DOCS)
  include(cmake/libelementarylook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libelementarylook libelementarylook_plugin EXPORT libelementarylook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libelementarylook-targets
  NAMESPACE   elementarylook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libelementarylook)
configure_package_config_file(cmake/libelementarylook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libelementarylook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libelementarylook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libelementarylook-config-version.cmake
  COMPATIBILITY ${libelementarylook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libelementarylook-config.cmake
    ${PROJECT_BINARY_DIR}/libelementarylook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libelementarylook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libelementarylook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBELEMENTARYLOOK_BUILD_TESTS)
  if(NOT libelementarylook_unit_tests)
    message(STATUS "libelementarylook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
