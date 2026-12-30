# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libos2warplook/libos2warplook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libos2warplook VERSION 0.1.0
  DESCRIPTION "The look of OS/2 Warp 4 for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libos2warplook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBOS2WARPLOOK_BUILD_TESTS "Build libos2warplook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBOS2WARPLOOK_BUILD_API_DOCS "Add the target libos2warplook_api_docs (requires Doxygen)" OFF)
option(LIBOS2WARPLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBOS2WARPLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBOS2WARPLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libos2warplook.so.0.1 and
# SameMinorVersion during 0.x, libos2warplook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libos2warplook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libos2warplook_compatibility SameMinorVersion)
else()
  set(libos2warplook_soversion ${PROJECT_VERSION_MAJOR})
  set(libos2warplook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libos2warplook.a / libos2warplook.so, imported as os2warplook::os2warplook.
add_library(libos2warplook)
add_library(os2warplook::os2warplook ALIAS libos2warplook)
set_target_properties(libos2warplook PROPERTIES
  OUTPUT_NAME               os2warplook
  EXPORT_NAME               os2warplook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libos2warplookd.a next to libos2warplook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libos2warplook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libos2warplook/...> prefix.
generate_export_header(libos2warplook
  BASE_NAME        libos2warplook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libos2warplook/export.hpp)
configure_file(libos2warplook/version.hpp.in ${PROJECT_BINARY_DIR}/libos2warplook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libos2warplook_sources
  libos2warplook/os2_warp_colors.cpp
  libos2warplook/os2_warp_control_look.cpp
  libos2warplook/os2_warp_control_look_containers.cpp
  libos2warplook/os2_warp_control_look_lists.cpp
  libos2warplook/os2_warp_drawing.cpp
  libos2warplook/os2_warp_palette.cpp
  libos2warplook/os2_warp_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libos2warplook
  PRIVATE
    ${libos2warplook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libos2warplook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libos2warplook/os2_warp_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libos2warplook/export.hpp
      ${PROJECT_BINARY_DIR}/libos2warplook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libos2warplook/private/os2_warp_colors.hpp
      libos2warplook/private/os2_warp_control_look.hpp
      libos2warplook/private/os2_warp_drawing.hpp
      libos2warplook/private/os2_warp_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libos2warplook PUBLIC cxx_std_23)
target_link_libraries(libos2warplook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libos2warplook PUBLIC LIBOS2WARPLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-os2-warp.so. It compiles the look's sources itself, since a shared
# libos2warplook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libos2warplook_plugin MODULE libos2warplook/os2_warp_look_plugin.cpp ${libos2warplook_sources})
add_library(os2warplook::plugin ALIAS libos2warplook_plugin)
generate_export_header(libos2warplook_plugin
  BASE_NAME        libos2warplook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libos2warplook/private/plugin_export.hpp)
set_target_properties(libos2warplook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-os2-warp
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libos2warplook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libos2warplook_plugin PRIVATE LIBOS2WARPLOOK_STATIC_DEFINE)
target_compile_features(libos2warplook_plugin PRIVATE cxx_std_23)
target_link_libraries(libos2warplook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libos2warplook_type libos2warplook TYPE)
if(BUILD_TESTING AND LIBOS2WARPLOOK_BUILD_TESTS AND libos2warplook_type STREQUAL "STATIC_LIBRARY")
  set(libos2warplook_unit_tests ON)
else()
  set(libos2warplook_unit_tests OFF)
endif()

# libos2warplook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libos2warplook/os2_warp_colors.test.cpp -> target libos2warplook.os2_warp_colors.test
function(libos2warplook_add_unit_test source)
  if(NOT libos2warplook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libos2warplook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libos2warplook_add_unit_test(libos2warplook/os2_warp_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBOS2WARPLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libos2warplook/os2_warp_control_look.fuzz.cpp -> target
# libos2warplook.os2_warp_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBOS2WARPLOOK_FUZZING OR libos2warplook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libos2warplook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBOS2WARPLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libos2warplook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libos2warplook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libos2warplook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libos2warplook_add_fuzz_target(libos2warplook/os2_warp_control_look.fuzz.cpp)
libos2warplook_add_fuzz_target(libos2warplook/os2_warp_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBOS2WARPLOOK_BUILD_API_DOCS)
  include(cmake/libos2warplook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libos2warplook libos2warplook_plugin EXPORT libos2warplook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libos2warplook-targets
  NAMESPACE   os2warplook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libos2warplook)
configure_package_config_file(cmake/libos2warplook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libos2warplook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libos2warplook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libos2warplook-config-version.cmake
  COMPATIBILITY ${libos2warplook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libos2warplook-config.cmake
    ${PROJECT_BINARY_DIR}/libos2warplook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libos2warplook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libos2warplook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBOS2WARPLOOK_BUILD_TESTS)
  if(NOT libos2warplook_unit_tests)
    message(STATUS "libos2warplook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
