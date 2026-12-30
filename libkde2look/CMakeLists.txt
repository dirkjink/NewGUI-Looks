# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libkde2look/libkde2look/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libkde2look VERSION 0.1.0
  DESCRIPTION "The look KDE 2 for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libkde2look in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBKDE2LOOK_BUILD_TESTS "Build libkde2look unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBKDE2LOOK_BUILD_API_DOCS "Add the target libkde2look_api_docs (requires Doxygen)" OFF)
option(LIBKDE2LOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBKDE2LOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBKDE2LOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libkde2look.so.0.1 and
# SameMinorVersion during 0.x, libkde2look.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libkde2look_soversion 0.${PROJECT_VERSION_MINOR})
  set(libkde2look_compatibility SameMinorVersion)
else()
  set(libkde2look_soversion ${PROJECT_VERSION_MAJOR})
  set(libkde2look_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libkde2look.a / libkde2look.so, imported as kde2look::kde2look.
add_library(libkde2look)
add_library(kde2look::kde2look ALIAS libkde2look)
set_target_properties(libkde2look PROPERTIES
  OUTPUT_NAME               kde2look
  EXPORT_NAME               kde2look
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libkde2lookd.a next to libkde2look.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libkde2look_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libkde2look/...> prefix.
generate_export_header(libkde2look
  BASE_NAME        libkde2look
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libkde2look/export.hpp)
configure_file(libkde2look/version.hpp.in ${PROJECT_BINARY_DIR}/libkde2look/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libkde2look_sources
  libkde2look/kde2_colors.cpp
  libkde2look/kde2_control_look.cpp
  libkde2look/kde2_control_look_containers.cpp
  libkde2look/kde2_control_look_lists.cpp
  libkde2look/kde2_drawing.cpp
  libkde2look/kde2_palette.cpp
  libkde2look/kde2_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libkde2look
  PRIVATE
    ${libkde2look_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libkde2look/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libkde2look/kde2_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libkde2look/export.hpp
      ${PROJECT_BINARY_DIR}/libkde2look/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libkde2look/private/kde2_colors.hpp
      libkde2look/private/kde2_control_look.hpp
      libkde2look/private/kde2_drawing.hpp
      libkde2look/private/kde2_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libkde2look PUBLIC cxx_std_23)
target_link_libraries(libkde2look PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libkde2look PUBLIC LIBKDE2LOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-kde2.so. It compiles the look's sources itself, since a shared
# libkde2look exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libkde2look_plugin MODULE libkde2look/kde2_look_plugin.cpp ${libkde2look_sources})
add_library(kde2look::plugin ALIAS libkde2look_plugin)
generate_export_header(libkde2look_plugin
  BASE_NAME        libkde2look_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libkde2look/private/plugin_export.hpp)
set_target_properties(libkde2look_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-kde2
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libkde2look_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libkde2look_plugin PRIVATE LIBKDE2LOOK_STATIC_DEFINE)
target_compile_features(libkde2look_plugin PRIVATE cxx_std_23)
target_link_libraries(libkde2look_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libkde2look_type libkde2look TYPE)
if(BUILD_TESTING AND LIBKDE2LOOK_BUILD_TESTS AND libkde2look_type STREQUAL "STATIC_LIBRARY")
  set(libkde2look_unit_tests ON)
else()
  set(libkde2look_unit_tests OFF)
endif()

# libkde2look_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libkde2look/kde2_colors.test.cpp -> target libkde2look.kde2_colors.test
function(libkde2look_add_unit_test source)
  if(NOT libkde2look_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libkde2look)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libkde2look_add_unit_test(libkde2look/kde2_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBKDE2LOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libkde2look/kde2_control_look.fuzz.cpp -> target
# libkde2look.kde2_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBKDE2LOOK_FUZZING OR libkde2look_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libkde2look_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBKDE2LOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libkde2look lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libkde2look_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libkde2look lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libkde2look_add_fuzz_target(libkde2look/kde2_control_look.fuzz.cpp)
libkde2look_add_fuzz_target(libkde2look/kde2_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBKDE2LOOK_BUILD_API_DOCS)
  include(cmake/libkde2look-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libkde2look libkde2look_plugin EXPORT libkde2look-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libkde2look-targets
  NAMESPACE   kde2look::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libkde2look)
configure_package_config_file(cmake/libkde2look-config.cmake.in
  ${PROJECT_BINARY_DIR}/libkde2look-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libkde2look)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libkde2look-config-version.cmake
  COMPATIBILITY ${libkde2look_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libkde2look-config.cmake
    ${PROJECT_BINARY_DIR}/libkde2look-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libkde2look)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libkde2look)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBKDE2LOOK_BUILD_TESTS)
  if(NOT libkde2look_unit_tests)
    message(STATUS "libkde2look: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
