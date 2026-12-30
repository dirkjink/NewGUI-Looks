# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libfvwmlook/libfvwmlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libfvwmlook VERSION 0.1.0
  DESCRIPTION "The look of OpenBSD with the window manager fvwm for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libfvwmlook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBFVWMLOOK_BUILD_TESTS "Build libfvwmlook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBFVWMLOOK_BUILD_API_DOCS "Add the target libfvwmlook_api_docs (requires Doxygen)" OFF)
option(LIBFVWMLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBFVWMLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBFVWMLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# The controls are those of the look Athena, OpenBSD's own programs being
# drawn by the Athena widgets.
if(NOT TARGET athenalook::athenalook)
  find_package(libathenalook 0.1 CONFIG REQUIRED)
endif()

# --- Version compatibility ------------------------------------------------------
# Semantic versioning: a new major version may break the API and ABI, and so
# may every new minor version while the major version is 0. The soname and
# the installed package's compatibility follow that: libfvwmlook.so.0.1 and
# SameMinorVersion during 0.x, libfvwmlook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libfvwmlook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libfvwmlook_compatibility SameMinorVersion)
else()
  set(libfvwmlook_soversion ${PROJECT_VERSION_MAJOR})
  set(libfvwmlook_compatibility SameMajorVersion)
endif()

# A shared libathenalook lies beside the library and the plugin once installed.
if(APPLE)
  set(libfvwmlook_rpath "@loader_path")
else()
  set(libfvwmlook_rpath "$ORIGIN")
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libfvwmlook.a / libfvwmlook.so, imported as fvwmlook::fvwmlook.
add_library(libfvwmlook)
add_library(fvwmlook::fvwmlook ALIAS libfvwmlook)
set_target_properties(libfvwmlook PROPERTIES
  OUTPUT_NAME               fvwmlook
  EXPORT_NAME               fvwmlook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libfvwmlookd.a next to libfvwmlook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libfvwmlook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON
  INSTALL_RPATH             "${libfvwmlook_rpath}")

# Generated headers live in the binary tree but keep the <libfvwmlook/...> prefix.
generate_export_header(libfvwmlook
  BASE_NAME        libfvwmlook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libfvwmlook/export.hpp)
configure_file(libfvwmlook/version.hpp.in ${PROJECT_BINARY_DIR}/libfvwmlook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libfvwmlook_sources
  libfvwmlook/fvwm_colors.cpp
  libfvwmlook/fvwm_look.cpp
  libfvwmlook/fvwm_palette.cpp
  libfvwmlook/fvwm_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libfvwmlook
  PRIVATE
    ${libfvwmlook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libfvwmlook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libfvwmlook/fvwm_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libfvwmlook/export.hpp
      ${PROJECT_BINARY_DIR}/libfvwmlook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libfvwmlook/private/fvwm_colors.hpp
      libfvwmlook/private/fvwm_variant.hpp
      libfvwmlook/private/fvwm_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libfvwmlook PUBLIC cxx_std_23)
target_link_libraries(libfvwmlook PUBLIC ngui::ngui PRIVATE athenalook::athenalook)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libfvwmlook PUBLIC LIBFVWMLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-fvwm.so. It compiles the look's sources itself, since a shared
# libfvwmlook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libfvwmlook_plugin MODULE libfvwmlook/fvwm_look_plugin.cpp ${libfvwmlook_sources})
add_library(fvwmlook::plugin ALIAS libfvwmlook_plugin)
generate_export_header(libfvwmlook_plugin
  BASE_NAME        libfvwmlook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libfvwmlook/private/plugin_export.hpp)
set_target_properties(libfvwmlook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-fvwm
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON
  INSTALL_RPATH             "${libfvwmlook_rpath}")
target_include_directories(libfvwmlook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libfvwmlook_plugin PRIVATE LIBFVWMLOOK_STATIC_DEFINE)
target_compile_features(libfvwmlook_plugin PRIVATE cxx_std_23)
target_link_libraries(libfvwmlook_plugin PRIVATE ngui::ngui athenalook::athenalook)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libfvwmlook_type libfvwmlook TYPE)
if(BUILD_TESTING AND LIBFVWMLOOK_BUILD_TESTS AND libfvwmlook_type STREQUAL "STATIC_LIBRARY")
  set(libfvwmlook_unit_tests ON)
else()
  set(libfvwmlook_unit_tests OFF)
endif()

# libfvwmlook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libfvwmlook/fvwm_colors.test.cpp -> target libfvwmlook.fvwm_colors.test
function(libfvwmlook_add_unit_test source)
  if(NOT libfvwmlook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libfvwmlook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libfvwmlook_add_unit_test(libfvwmlook/fvwm_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBFVWMLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libfvwmlook/fvwm_window_decorator.fuzz.cpp -> target
# libfvwmlook.fvwm_window_decorator.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBFVWMLOOK_FUZZING OR libfvwmlook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libfvwmlook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBFVWMLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libfvwmlook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libfvwmlook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libfvwmlook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libfvwmlook_add_fuzz_target(libfvwmlook/fvwm_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBFVWMLOOK_BUILD_API_DOCS)
  include(cmake/libfvwmlook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libfvwmlook libfvwmlook_plugin EXPORT libfvwmlook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libfvwmlook-targets
  NAMESPACE   fvwmlook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libfvwmlook)
configure_package_config_file(cmake/libfvwmlook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libfvwmlook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libfvwmlook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libfvwmlook-config-version.cmake
  COMPATIBILITY ${libfvwmlook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libfvwmlook-config.cmake
    ${PROJECT_BINARY_DIR}/libfvwmlook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libfvwmlook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libfvwmlook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBFVWMLOOK_BUILD_TESTS)
  if(NOT libfvwmlook_unit_tests)
    message(STATUS "libfvwmlook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
