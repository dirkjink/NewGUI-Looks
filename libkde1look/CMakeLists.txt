# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libkde1look/libkde1look/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libkde1look VERSION 0.1.0
  DESCRIPTION "The look KDE 1 for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libkde1look in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBKDE1LOOK_BUILD_TESTS "Build libkde1look unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBKDE1LOOK_BUILD_API_DOCS "Add the target libkde1look_api_docs (requires Doxygen)" OFF)
option(LIBKDE1LOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBKDE1LOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBKDE1LOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libkde1look.so.0.1 and
# SameMinorVersion during 0.x, libkde1look.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libkde1look_soversion 0.${PROJECT_VERSION_MINOR})
  set(libkde1look_compatibility SameMinorVersion)
else()
  set(libkde1look_soversion ${PROJECT_VERSION_MAJOR})
  set(libkde1look_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libkde1look.a / libkde1look.so, imported as kde1look::kde1look.
add_library(libkde1look)
add_library(kde1look::kde1look ALIAS libkde1look)
set_target_properties(libkde1look PROPERTIES
  OUTPUT_NAME               kde1look
  EXPORT_NAME               kde1look
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libkde1lookd.a next to libkde1look.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libkde1look_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libkde1look/...> prefix.
generate_export_header(libkde1look
  BASE_NAME        libkde1look
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libkde1look/export.hpp)
configure_file(libkde1look/version.hpp.in ${PROJECT_BINARY_DIR}/libkde1look/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libkde1look_sources
  libkde1look/kde1_colors.cpp
  libkde1look/kde1_control_look.cpp
  libkde1look/kde1_control_look_containers.cpp
  libkde1look/kde1_control_look_lists.cpp
  libkde1look/kde1_drawing.cpp
  libkde1look/kde1_palette.cpp
  libkde1look/kde1_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libkde1look
  PRIVATE
    ${libkde1look_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libkde1look/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libkde1look/kde1_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libkde1look/export.hpp
      ${PROJECT_BINARY_DIR}/libkde1look/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libkde1look/private/kde1_colors.hpp
      libkde1look/private/kde1_control_look.hpp
      libkde1look/private/kde1_drawing.hpp
      libkde1look/private/kde1_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libkde1look PUBLIC cxx_std_23)
target_link_libraries(libkde1look PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libkde1look PUBLIC LIBKDE1LOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-kde1.so. It compiles the look's sources itself, since a shared
# libkde1look exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libkde1look_plugin MODULE libkde1look/kde1_look_plugin.cpp ${libkde1look_sources})
add_library(kde1look::plugin ALIAS libkde1look_plugin)
generate_export_header(libkde1look_plugin
  BASE_NAME        libkde1look_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libkde1look/private/plugin_export.hpp)
set_target_properties(libkde1look_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-kde1
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libkde1look_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libkde1look_plugin PRIVATE LIBKDE1LOOK_STATIC_DEFINE)
target_compile_features(libkde1look_plugin PRIVATE cxx_std_23)
target_link_libraries(libkde1look_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libkde1look_type libkde1look TYPE)
if(BUILD_TESTING AND LIBKDE1LOOK_BUILD_TESTS AND libkde1look_type STREQUAL "STATIC_LIBRARY")
  set(libkde1look_unit_tests ON)
else()
  set(libkde1look_unit_tests OFF)
endif()

# libkde1look_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libkde1look/kde1_colors.test.cpp -> target libkde1look.kde1_colors.test
function(libkde1look_add_unit_test source)
  if(NOT libkde1look_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libkde1look)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libkde1look_add_unit_test(libkde1look/kde1_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBKDE1LOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libkde1look/kde1_control_look.fuzz.cpp -> target
# libkde1look.kde1_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBKDE1LOOK_FUZZING OR libkde1look_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libkde1look_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBKDE1LOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libkde1look lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libkde1look_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libkde1look lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libkde1look_add_fuzz_target(libkde1look/kde1_control_look.fuzz.cpp)
libkde1look_add_fuzz_target(libkde1look/kde1_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBKDE1LOOK_BUILD_API_DOCS)
  include(cmake/libkde1look-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libkde1look libkde1look_plugin EXPORT libkde1look-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libkde1look-targets
  NAMESPACE   kde1look::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libkde1look)
configure_package_config_file(cmake/libkde1look-config.cmake.in
  ${PROJECT_BINARY_DIR}/libkde1look-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libkde1look)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libkde1look-config-version.cmake
  COMPATIBILITY ${libkde1look_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libkde1look-config.cmake
    ${PROJECT_BINARY_DIR}/libkde1look-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libkde1look)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libkde1look)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBKDE1LOOK_BUILD_TESTS)
  if(NOT libkde1look_unit_tests)
    message(STATUS "libkde1look: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
