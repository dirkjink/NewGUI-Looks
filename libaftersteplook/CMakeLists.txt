# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libaftersteplook/libaftersteplook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libaftersteplook VERSION 0.1.0
  DESCRIPTION "The look AfterStep for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libaftersteplook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBAFTERSTEPLOOK_BUILD_TESTS "Build libaftersteplook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBAFTERSTEPLOOK_BUILD_API_DOCS "Add the target libaftersteplook_api_docs (requires Doxygen)" OFF)
option(LIBAFTERSTEPLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBAFTERSTEPLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBAFTERSTEPLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libaftersteplook.so.0.1 and
# SameMinorVersion during 0.x, libaftersteplook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libaftersteplook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libaftersteplook_compatibility SameMinorVersion)
else()
  set(libaftersteplook_soversion ${PROJECT_VERSION_MAJOR})
  set(libaftersteplook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libaftersteplook.a / libaftersteplook.so, imported as aftersteplook::aftersteplook.
add_library(libaftersteplook)
add_library(aftersteplook::aftersteplook ALIAS libaftersteplook)
set_target_properties(libaftersteplook PROPERTIES
  OUTPUT_NAME               aftersteplook
  EXPORT_NAME               aftersteplook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libaftersteplookd.a next to libaftersteplook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libaftersteplook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libaftersteplook/...> prefix.
generate_export_header(libaftersteplook
  BASE_NAME        libaftersteplook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libaftersteplook/export.hpp)
configure_file(libaftersteplook/version.hpp.in ${PROJECT_BINARY_DIR}/libaftersteplook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libaftersteplook_sources
  libaftersteplook/afterstep_colors.cpp
  libaftersteplook/afterstep_control_look.cpp
  libaftersteplook/afterstep_control_look_containers.cpp
  libaftersteplook/afterstep_control_look_lists.cpp
  libaftersteplook/afterstep_drawing.cpp
  libaftersteplook/afterstep_palette.cpp
  libaftersteplook/afterstep_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libaftersteplook
  PRIVATE
    ${libaftersteplook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libaftersteplook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libaftersteplook/afterstep_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libaftersteplook/export.hpp
      ${PROJECT_BINARY_DIR}/libaftersteplook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libaftersteplook/private/afterstep_colors.hpp
      libaftersteplook/private/afterstep_control_look.hpp
      libaftersteplook/private/afterstep_drawing.hpp
      libaftersteplook/private/afterstep_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libaftersteplook PUBLIC cxx_std_23)
target_link_libraries(libaftersteplook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libaftersteplook PUBLIC LIBAFTERSTEPLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-afterstep.so. It compiles the look's sources itself, since a shared
# libaftersteplook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libaftersteplook_plugin MODULE libaftersteplook/afterstep_look_plugin.cpp ${libaftersteplook_sources})
add_library(aftersteplook::plugin ALIAS libaftersteplook_plugin)
generate_export_header(libaftersteplook_plugin
  BASE_NAME        libaftersteplook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libaftersteplook/private/plugin_export.hpp)
set_target_properties(libaftersteplook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-afterstep
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libaftersteplook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libaftersteplook_plugin PRIVATE LIBAFTERSTEPLOOK_STATIC_DEFINE)
target_compile_features(libaftersteplook_plugin PRIVATE cxx_std_23)
target_link_libraries(libaftersteplook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libaftersteplook_type libaftersteplook TYPE)
if(BUILD_TESTING AND LIBAFTERSTEPLOOK_BUILD_TESTS AND libaftersteplook_type STREQUAL "STATIC_LIBRARY")
  set(libaftersteplook_unit_tests ON)
else()
  set(libaftersteplook_unit_tests OFF)
endif()

# libaftersteplook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libaftersteplook/afterstep_colors.test.cpp -> target libaftersteplook.afterstep_colors.test
function(libaftersteplook_add_unit_test source)
  if(NOT libaftersteplook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libaftersteplook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libaftersteplook_add_unit_test(libaftersteplook/afterstep_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBAFTERSTEPLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libaftersteplook/afterstep_control_look.fuzz.cpp -> target
# libaftersteplook.afterstep_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBAFTERSTEPLOOK_FUZZING OR libaftersteplook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libaftersteplook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBAFTERSTEPLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libaftersteplook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libaftersteplook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libaftersteplook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libaftersteplook_add_fuzz_target(libaftersteplook/afterstep_control_look.fuzz.cpp)
libaftersteplook_add_fuzz_target(libaftersteplook/afterstep_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBAFTERSTEPLOOK_BUILD_API_DOCS)
  include(cmake/libaftersteplook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libaftersteplook libaftersteplook_plugin EXPORT libaftersteplook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libaftersteplook-targets
  NAMESPACE   aftersteplook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libaftersteplook)
configure_package_config_file(cmake/libaftersteplook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libaftersteplook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libaftersteplook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libaftersteplook-config-version.cmake
  COMPATIBILITY ${libaftersteplook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libaftersteplook-config.cmake
    ${PROJECT_BINARY_DIR}/libaftersteplook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libaftersteplook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libaftersteplook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBAFTERSTEPLOOK_BUILD_TESTS)
  if(NOT libaftersteplook_unit_tests)
    message(STATUS "libaftersteplook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
