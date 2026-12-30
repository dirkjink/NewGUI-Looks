# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libsyllablelook/libsyllablelook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libsyllablelook VERSION 0.1.0
  DESCRIPTION "The look Syllable for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libsyllablelook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBSYLLABLELOOK_BUILD_TESTS "Build libsyllablelook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBSYLLABLELOOK_BUILD_API_DOCS "Add the target libsyllablelook_api_docs (requires Doxygen)" OFF)
option(LIBSYLLABLELOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBSYLLABLELOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBSYLLABLELOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libsyllablelook.so.0.1 and
# SameMinorVersion during 0.x, libsyllablelook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libsyllablelook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libsyllablelook_compatibility SameMinorVersion)
else()
  set(libsyllablelook_soversion ${PROJECT_VERSION_MAJOR})
  set(libsyllablelook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libsyllablelook.a / libsyllablelook.so, imported as syllablelook::syllablelook.
add_library(libsyllablelook)
add_library(syllablelook::syllablelook ALIAS libsyllablelook)
set_target_properties(libsyllablelook PROPERTIES
  OUTPUT_NAME               syllablelook
  EXPORT_NAME               syllablelook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libsyllablelookd.a next to libsyllablelook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libsyllablelook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libsyllablelook/...> prefix.
generate_export_header(libsyllablelook
  BASE_NAME        libsyllablelook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libsyllablelook/export.hpp)
configure_file(libsyllablelook/version.hpp.in ${PROJECT_BINARY_DIR}/libsyllablelook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libsyllablelook_sources
  libsyllablelook/syllable_colors.cpp
  libsyllablelook/syllable_control_look.cpp
  libsyllablelook/syllable_control_look_containers.cpp
  libsyllablelook/syllable_control_look_lists.cpp
  libsyllablelook/syllable_drawing.cpp
  libsyllablelook/syllable_palette.cpp
  libsyllablelook/syllable_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libsyllablelook
  PRIVATE
    ${libsyllablelook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libsyllablelook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libsyllablelook/syllable_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libsyllablelook/export.hpp
      ${PROJECT_BINARY_DIR}/libsyllablelook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libsyllablelook/private/syllable_colors.hpp
      libsyllablelook/private/syllable_control_look.hpp
      libsyllablelook/private/syllable_drawing.hpp
      libsyllablelook/private/syllable_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libsyllablelook PUBLIC cxx_std_23)
target_link_libraries(libsyllablelook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libsyllablelook PUBLIC LIBSYLLABLELOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-syllable.so. It compiles the look's sources itself, since a shared
# libsyllablelook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libsyllablelook_plugin MODULE libsyllablelook/syllable_look_plugin.cpp ${libsyllablelook_sources})
add_library(syllablelook::plugin ALIAS libsyllablelook_plugin)
generate_export_header(libsyllablelook_plugin
  BASE_NAME        libsyllablelook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libsyllablelook/private/plugin_export.hpp)
set_target_properties(libsyllablelook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-syllable
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libsyllablelook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libsyllablelook_plugin PRIVATE LIBSYLLABLELOOK_STATIC_DEFINE)
target_compile_features(libsyllablelook_plugin PRIVATE cxx_std_23)
target_link_libraries(libsyllablelook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libsyllablelook_type libsyllablelook TYPE)
if(BUILD_TESTING AND LIBSYLLABLELOOK_BUILD_TESTS AND libsyllablelook_type STREQUAL "STATIC_LIBRARY")
  set(libsyllablelook_unit_tests ON)
else()
  set(libsyllablelook_unit_tests OFF)
endif()

# libsyllablelook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libsyllablelook/syllable_colors.test.cpp -> target libsyllablelook.syllable_colors.test
function(libsyllablelook_add_unit_test source)
  if(NOT libsyllablelook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libsyllablelook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libsyllablelook_add_unit_test(libsyllablelook/syllable_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBSYLLABLELOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libsyllablelook/syllable_control_look.fuzz.cpp -> target
# libsyllablelook.syllable_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBSYLLABLELOOK_FUZZING OR libsyllablelook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libsyllablelook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBSYLLABLELOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libsyllablelook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libsyllablelook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libsyllablelook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libsyllablelook_add_fuzz_target(libsyllablelook/syllable_control_look.fuzz.cpp)
libsyllablelook_add_fuzz_target(libsyllablelook/syllable_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBSYLLABLELOOK_BUILD_API_DOCS)
  include(cmake/libsyllablelook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libsyllablelook libsyllablelook_plugin EXPORT libsyllablelook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libsyllablelook-targets
  NAMESPACE   syllablelook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libsyllablelook)
configure_package_config_file(cmake/libsyllablelook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libsyllablelook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libsyllablelook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libsyllablelook-config-version.cmake
  COMPATIBILITY ${libsyllablelook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libsyllablelook-config.cmake
    ${PROJECT_BINARY_DIR}/libsyllablelook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libsyllablelook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libsyllablelook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBSYLLABLELOOK_BUILD_TESTS)
  if(NOT libsyllablelook_unit_tests)
    message(STATUS "libsyllablelook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
