# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libenlightenmentlook/libenlightenmentlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libenlightenmentlook VERSION 0.1.0
  DESCRIPTION "Enlightenment, the look of the Enlightenment desktop, for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libenlightenmentlook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBENLIGHTENMENTLOOK_BUILD_TESTS "Build libenlightenmentlook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBENLIGHTENMENTLOOK_BUILD_API_DOCS "Add the target libenlightenmentlook_api_docs (requires Doxygen)" OFF)
option(LIBENLIGHTENMENTLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBENLIGHTENMENTLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBENLIGHTENMENTLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libenlightenmentlook.so.0.1 and
# SameMinorVersion during 0.x, libenlightenmentlook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libenlightenmentlook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libenlightenmentlook_compatibility SameMinorVersion)
else()
  set(libenlightenmentlook_soversion ${PROJECT_VERSION_MAJOR})
  set(libenlightenmentlook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libenlightenmentlook.a / libenlightenmentlook.so, imported as enlightenmentlook::enlightenmentlook.
add_library(libenlightenmentlook)
add_library(enlightenmentlook::enlightenmentlook ALIAS libenlightenmentlook)
set_target_properties(libenlightenmentlook PROPERTIES
  OUTPUT_NAME               enlightenmentlook
  EXPORT_NAME               enlightenmentlook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libenlightenmentlookd.a next to libenlightenmentlook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libenlightenmentlook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libenlightenmentlook/...> prefix.
generate_export_header(libenlightenmentlook
  BASE_NAME        libenlightenmentlook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libenlightenmentlook/export.hpp)
configure_file(libenlightenmentlook/version.hpp.in ${PROJECT_BINARY_DIR}/libenlightenmentlook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libenlightenmentlook_sources
  libenlightenmentlook/enlightenment_colors.cpp
  libenlightenmentlook/enlightenment_control_look.cpp
  libenlightenmentlook/enlightenment_control_look_containers.cpp
  libenlightenmentlook/enlightenment_control_look_lists.cpp
  libenlightenmentlook/enlightenment_drawing.cpp
  libenlightenmentlook/enlightenment_palette.cpp
  libenlightenmentlook/enlightenment_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libenlightenmentlook
  PRIVATE
    ${libenlightenmentlook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libenlightenmentlook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libenlightenmentlook/enlightenment_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libenlightenmentlook/export.hpp
      ${PROJECT_BINARY_DIR}/libenlightenmentlook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libenlightenmentlook/private/enlightenment_colors.hpp
      libenlightenmentlook/private/enlightenment_control_look.hpp
      libenlightenmentlook/private/enlightenment_drawing.hpp
      libenlightenmentlook/private/enlightenment_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libenlightenmentlook PUBLIC cxx_std_23)
target_link_libraries(libenlightenmentlook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libenlightenmentlook PUBLIC LIBENLIGHTENMENTLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-enlightenment.so. It compiles the look's sources itself, since a shared
# libenlightenmentlook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libenlightenmentlook_plugin MODULE libenlightenmentlook/enlightenment_look_plugin.cpp ${libenlightenmentlook_sources})
add_library(enlightenmentlook::plugin ALIAS libenlightenmentlook_plugin)
generate_export_header(libenlightenmentlook_plugin
  BASE_NAME        libenlightenmentlook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libenlightenmentlook/private/plugin_export.hpp)
set_target_properties(libenlightenmentlook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-enlightenment
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libenlightenmentlook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libenlightenmentlook_plugin PRIVATE LIBENLIGHTENMENTLOOK_STATIC_DEFINE)
target_compile_features(libenlightenmentlook_plugin PRIVATE cxx_std_23)
target_link_libraries(libenlightenmentlook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libenlightenmentlook_type libenlightenmentlook TYPE)
if(BUILD_TESTING AND LIBENLIGHTENMENTLOOK_BUILD_TESTS AND libenlightenmentlook_type STREQUAL "STATIC_LIBRARY")
  set(libenlightenmentlook_unit_tests ON)
else()
  set(libenlightenmentlook_unit_tests OFF)
endif()

# libenlightenmentlook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libenlightenmentlook/enlightenment_colors.test.cpp -> target libenlightenmentlook.enlightenment_colors.test
function(libenlightenmentlook_add_unit_test source)
  if(NOT libenlightenmentlook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libenlightenmentlook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libenlightenmentlook_add_unit_test(libenlightenmentlook/enlightenment_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBENLIGHTENMENTLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libenlightenmentlook/enlightenment_control_look.fuzz.cpp -> target
# libenlightenmentlook.enlightenment_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBENLIGHTENMENTLOOK_FUZZING OR libenlightenmentlook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libenlightenmentlook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBENLIGHTENMENTLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libenlightenmentlook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libenlightenmentlook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libenlightenmentlook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libenlightenmentlook_add_fuzz_target(libenlightenmentlook/enlightenment_control_look.fuzz.cpp)
libenlightenmentlook_add_fuzz_target(libenlightenmentlook/enlightenment_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBENLIGHTENMENTLOOK_BUILD_API_DOCS)
  include(cmake/libenlightenmentlook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libenlightenmentlook libenlightenmentlook_plugin EXPORT libenlightenmentlook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libenlightenmentlook-targets
  NAMESPACE   enlightenmentlook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libenlightenmentlook)
configure_package_config_file(cmake/libenlightenmentlook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libenlightenmentlook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libenlightenmentlook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libenlightenmentlook-config-version.cmake
  COMPATIBILITY ${libenlightenmentlook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libenlightenmentlook-config.cmake
    ${PROJECT_BINARY_DIR}/libenlightenmentlook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libenlightenmentlook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libenlightenmentlook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBENLIGHTENMENTLOOK_BUILD_TESTS)
  if(NOT libenlightenmentlook_unit_tests)
    message(STATUS "libenlightenmentlook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
