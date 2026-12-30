# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libnumixlook/libnumixlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libnumixlook VERSION 0.1.0
  DESCRIPTION "Numix, the look of the theme Numix, for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libnumixlook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBNUMIXLOOK_BUILD_TESTS "Build libnumixlook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBNUMIXLOOK_BUILD_API_DOCS "Add the target libnumixlook_api_docs (requires Doxygen)" OFF)
option(LIBNUMIXLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBNUMIXLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBNUMIXLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libnumixlook.so.0.1 and
# SameMinorVersion during 0.x, libnumixlook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libnumixlook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libnumixlook_compatibility SameMinorVersion)
else()
  set(libnumixlook_soversion ${PROJECT_VERSION_MAJOR})
  set(libnumixlook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libnumixlook.a / libnumixlook.so, imported as numixlook::numixlook.
add_library(libnumixlook)
add_library(numixlook::numixlook ALIAS libnumixlook)
set_target_properties(libnumixlook PROPERTIES
  OUTPUT_NAME               numixlook
  EXPORT_NAME               numixlook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libnumixlookd.a next to libnumixlook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libnumixlook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libnumixlook/...> prefix.
generate_export_header(libnumixlook
  BASE_NAME        libnumixlook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libnumixlook/export.hpp)
configure_file(libnumixlook/version.hpp.in ${PROJECT_BINARY_DIR}/libnumixlook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libnumixlook_sources
  libnumixlook/numix_colors.cpp
  libnumixlook/numix_control_look.cpp
  libnumixlook/numix_control_look_containers.cpp
  libnumixlook/numix_control_look_lists.cpp
  libnumixlook/numix_drawing.cpp
  libnumixlook/numix_palette.cpp
  libnumixlook/numix_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libnumixlook
  PRIVATE
    ${libnumixlook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libnumixlook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libnumixlook/numix_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libnumixlook/export.hpp
      ${PROJECT_BINARY_DIR}/libnumixlook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libnumixlook/private/numix_colors.hpp
      libnumixlook/private/numix_control_look.hpp
      libnumixlook/private/numix_drawing.hpp
      libnumixlook/private/numix_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libnumixlook PUBLIC cxx_std_23)
target_link_libraries(libnumixlook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libnumixlook PUBLIC LIBNUMIXLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-numix.so. It compiles the look's sources itself, since a shared
# libnumixlook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libnumixlook_plugin MODULE libnumixlook/numix_look_plugin.cpp ${libnumixlook_sources})
add_library(numixlook::plugin ALIAS libnumixlook_plugin)
generate_export_header(libnumixlook_plugin
  BASE_NAME        libnumixlook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libnumixlook/private/plugin_export.hpp)
set_target_properties(libnumixlook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-numix
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libnumixlook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libnumixlook_plugin PRIVATE LIBNUMIXLOOK_STATIC_DEFINE)
target_compile_features(libnumixlook_plugin PRIVATE cxx_std_23)
target_link_libraries(libnumixlook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libnumixlook_type libnumixlook TYPE)
if(BUILD_TESTING AND LIBNUMIXLOOK_BUILD_TESTS AND libnumixlook_type STREQUAL "STATIC_LIBRARY")
  set(libnumixlook_unit_tests ON)
else()
  set(libnumixlook_unit_tests OFF)
endif()

# libnumixlook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libnumixlook/numix_colors.test.cpp -> target libnumixlook.numix_colors.test
function(libnumixlook_add_unit_test source)
  if(NOT libnumixlook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libnumixlook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libnumixlook_add_unit_test(libnumixlook/numix_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBNUMIXLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libnumixlook/numix_control_look.fuzz.cpp -> target
# libnumixlook.numix_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBNUMIXLOOK_FUZZING OR libnumixlook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libnumixlook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBNUMIXLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libnumixlook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libnumixlook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libnumixlook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libnumixlook_add_fuzz_target(libnumixlook/numix_control_look.fuzz.cpp)
libnumixlook_add_fuzz_target(libnumixlook/numix_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBNUMIXLOOK_BUILD_API_DOCS)
  include(cmake/libnumixlook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libnumixlook libnumixlook_plugin EXPORT libnumixlook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libnumixlook-targets
  NAMESPACE   numixlook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libnumixlook)
configure_package_config_file(cmake/libnumixlook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libnumixlook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libnumixlook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libnumixlook-config-version.cmake
  COMPATIBILITY ${libnumixlook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libnumixlook-config.cmake
    ${PROJECT_BINARY_DIR}/libnumixlook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libnumixlook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libnumixlook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBNUMIXLOOK_BUILD_TESTS)
  if(NOT libnumixlook_unit_tests)
    message(STATUS "libnumixlook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
