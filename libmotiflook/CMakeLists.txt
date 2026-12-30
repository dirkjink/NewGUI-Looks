# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libmotiflook/libmotiflook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libmotiflook VERSION 0.1.0
  DESCRIPTION "Motif, the look of CDE, for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libmotiflook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBMOTIFLOOK_BUILD_TESTS "Build libmotiflook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBMOTIFLOOK_BUILD_API_DOCS "Add the target libmotiflook_api_docs (requires Doxygen)" OFF)
option(LIBMOTIFLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBMOTIFLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBMOTIFLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libmotiflook.so.0.1 and
# SameMinorVersion during 0.x, libmotiflook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libmotiflook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libmotiflook_compatibility SameMinorVersion)
else()
  set(libmotiflook_soversion ${PROJECT_VERSION_MAJOR})
  set(libmotiflook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libmotiflook.a / libmotiflook.so, imported as motiflook::motiflook.
add_library(libmotiflook)
add_library(motiflook::motiflook ALIAS libmotiflook)
set_target_properties(libmotiflook PROPERTIES
  OUTPUT_NAME               motiflook
  EXPORT_NAME               motiflook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libmotiflookd.a next to libmotiflook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libmotiflook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libmotiflook/...> prefix.
generate_export_header(libmotiflook
  BASE_NAME        libmotiflook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libmotiflook/export.hpp)
configure_file(libmotiflook/version.hpp.in ${PROJECT_BINARY_DIR}/libmotiflook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libmotiflook_sources
  libmotiflook/motif_colors.cpp
  libmotiflook/motif_control_look.cpp
  libmotiflook/motif_control_look_containers.cpp
  libmotiflook/motif_control_look_lists.cpp
  libmotiflook/motif_drawing.cpp
  libmotiflook/motif_palette.cpp
  libmotiflook/motif_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libmotiflook
  PRIVATE
    ${libmotiflook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libmotiflook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libmotiflook/motif_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libmotiflook/export.hpp
      ${PROJECT_BINARY_DIR}/libmotiflook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libmotiflook/private/motif_colors.hpp
      libmotiflook/private/motif_control_look.hpp
      libmotiflook/private/motif_drawing.hpp
      libmotiflook/private/motif_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libmotiflook PUBLIC cxx_std_23)
target_link_libraries(libmotiflook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libmotiflook PUBLIC LIBMOTIFLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-motif.so. It compiles the look's sources itself, since a shared
# libmotiflook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libmotiflook_plugin MODULE libmotiflook/motif_look_plugin.cpp ${libmotiflook_sources})
add_library(motiflook::plugin ALIAS libmotiflook_plugin)
generate_export_header(libmotiflook_plugin
  BASE_NAME        libmotiflook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libmotiflook/private/plugin_export.hpp)
set_target_properties(libmotiflook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-motif
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libmotiflook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libmotiflook_plugin PRIVATE LIBMOTIFLOOK_STATIC_DEFINE)
target_compile_features(libmotiflook_plugin PRIVATE cxx_std_23)
target_link_libraries(libmotiflook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libmotiflook_type libmotiflook TYPE)
if(BUILD_TESTING AND LIBMOTIFLOOK_BUILD_TESTS AND libmotiflook_type STREQUAL "STATIC_LIBRARY")
  set(libmotiflook_unit_tests ON)
else()
  set(libmotiflook_unit_tests OFF)
endif()

# libmotiflook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libmotiflook/motif_colors.test.cpp -> target libmotiflook.motif_colors.test
function(libmotiflook_add_unit_test source)
  if(NOT libmotiflook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libmotiflook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libmotiflook_add_unit_test(libmotiflook/motif_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBMOTIFLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libmotiflook/motif_control_look.fuzz.cpp -> target
# libmotiflook.motif_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBMOTIFLOOK_FUZZING OR libmotiflook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libmotiflook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBMOTIFLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libmotiflook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libmotiflook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libmotiflook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libmotiflook_add_fuzz_target(libmotiflook/motif_control_look.fuzz.cpp)
libmotiflook_add_fuzz_target(libmotiflook/motif_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBMOTIFLOOK_BUILD_API_DOCS)
  include(cmake/libmotiflook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libmotiflook libmotiflook_plugin EXPORT libmotiflook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libmotiflook-targets
  NAMESPACE   motiflook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libmotiflook)
configure_package_config_file(cmake/libmotiflook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libmotiflook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libmotiflook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libmotiflook-config-version.cmake
  COMPATIBILITY ${libmotiflook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libmotiflook-config.cmake
    ${PROJECT_BINARY_DIR}/libmotiflook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libmotiflook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libmotiflook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBMOTIFLOOK_BUILD_TESTS)
  if(NOT libmotiflook_unit_tests)
    message(STATUS "libmotiflook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
