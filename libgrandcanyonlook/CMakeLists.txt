# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libgrandcanyonlook/libgrandcanyonlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libgrandcanyonlook VERSION 0.1.0
  DESCRIPTION "The look Grand Canyon for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libgrandcanyonlook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBGRANDCANYONLOOK_BUILD_TESTS "Build libgrandcanyonlook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBGRANDCANYONLOOK_BUILD_API_DOCS "Add the target libgrandcanyonlook_api_docs (requires Doxygen)" OFF)
option(LIBGRANDCANYONLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBGRANDCANYONLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBGRANDCANYONLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libgrandcanyonlook.so.0.1 and
# SameMinorVersion during 0.x, libgrandcanyonlook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libgrandcanyonlook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libgrandcanyonlook_compatibility SameMinorVersion)
else()
  set(libgrandcanyonlook_soversion ${PROJECT_VERSION_MAJOR})
  set(libgrandcanyonlook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libgrandcanyonlook.a / libgrandcanyonlook.so, imported as grandcanyonlook::grandcanyonlook.
add_library(libgrandcanyonlook)
add_library(grandcanyonlook::grandcanyonlook ALIAS libgrandcanyonlook)
set_target_properties(libgrandcanyonlook PROPERTIES
  OUTPUT_NAME               grandcanyonlook
  EXPORT_NAME               grandcanyonlook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libgrandcanyonlookd.a next to libgrandcanyonlook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libgrandcanyonlook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libgrandcanyonlook/...> prefix.
generate_export_header(libgrandcanyonlook
  BASE_NAME        libgrandcanyonlook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libgrandcanyonlook/export.hpp)
configure_file(libgrandcanyonlook/version.hpp.in ${PROJECT_BINARY_DIR}/libgrandcanyonlook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libgrandcanyonlook_sources
  libgrandcanyonlook/grand_canyon_colors.cpp
  libgrandcanyonlook/grand_canyon_control_look.cpp
  libgrandcanyonlook/grand_canyon_control_look_containers.cpp
  libgrandcanyonlook/grand_canyon_control_look_lists.cpp
  libgrandcanyonlook/grand_canyon_drawing.cpp
  libgrandcanyonlook/grand_canyon_palette.cpp
  libgrandcanyonlook/grand_canyon_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libgrandcanyonlook
  PRIVATE
    ${libgrandcanyonlook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libgrandcanyonlook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libgrandcanyonlook/grand_canyon_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libgrandcanyonlook/export.hpp
      ${PROJECT_BINARY_DIR}/libgrandcanyonlook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libgrandcanyonlook/private/grand_canyon_colors.hpp
      libgrandcanyonlook/private/grand_canyon_control_look.hpp
      libgrandcanyonlook/private/grand_canyon_drawing.hpp
      libgrandcanyonlook/private/grand_canyon_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libgrandcanyonlook PUBLIC cxx_std_23)
target_link_libraries(libgrandcanyonlook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libgrandcanyonlook PUBLIC LIBGRANDCANYONLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-grand-canyon.so. It compiles the look's sources itself, since a shared
# libgrandcanyonlook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libgrandcanyonlook_plugin MODULE libgrandcanyonlook/grand_canyon_look_plugin.cpp ${libgrandcanyonlook_sources})
add_library(grandcanyonlook::plugin ALIAS libgrandcanyonlook_plugin)
generate_export_header(libgrandcanyonlook_plugin
  BASE_NAME        libgrandcanyonlook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libgrandcanyonlook/private/plugin_export.hpp)
set_target_properties(libgrandcanyonlook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-grand-canyon
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libgrandcanyonlook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libgrandcanyonlook_plugin PRIVATE LIBGRANDCANYONLOOK_STATIC_DEFINE)
target_compile_features(libgrandcanyonlook_plugin PRIVATE cxx_std_23)
target_link_libraries(libgrandcanyonlook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libgrandcanyonlook_type libgrandcanyonlook TYPE)
if(BUILD_TESTING AND LIBGRANDCANYONLOOK_BUILD_TESTS AND libgrandcanyonlook_type STREQUAL "STATIC_LIBRARY")
  set(libgrandcanyonlook_unit_tests ON)
else()
  set(libgrandcanyonlook_unit_tests OFF)
endif()

# libgrandcanyonlook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libgrandcanyonlook/grand_canyon_colors.test.cpp -> target libgrandcanyonlook.grand_canyon_colors.test
function(libgrandcanyonlook_add_unit_test source)
  if(NOT libgrandcanyonlook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libgrandcanyonlook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libgrandcanyonlook_add_unit_test(libgrandcanyonlook/grand_canyon_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBGRANDCANYONLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libgrandcanyonlook/grand_canyon_control_look.fuzz.cpp -> target
# libgrandcanyonlook.grand_canyon_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBGRANDCANYONLOOK_FUZZING OR libgrandcanyonlook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libgrandcanyonlook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBGRANDCANYONLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libgrandcanyonlook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libgrandcanyonlook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libgrandcanyonlook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libgrandcanyonlook_add_fuzz_target(libgrandcanyonlook/grand_canyon_control_look.fuzz.cpp)
libgrandcanyonlook_add_fuzz_target(libgrandcanyonlook/grand_canyon_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBGRANDCANYONLOOK_BUILD_API_DOCS)
  include(cmake/libgrandcanyonlook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libgrandcanyonlook libgrandcanyonlook_plugin EXPORT libgrandcanyonlook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libgrandcanyonlook-targets
  NAMESPACE   grandcanyonlook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libgrandcanyonlook)
configure_package_config_file(cmake/libgrandcanyonlook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libgrandcanyonlook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libgrandcanyonlook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libgrandcanyonlook-config-version.cmake
  COMPATIBILITY ${libgrandcanyonlook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libgrandcanyonlook-config.cmake
    ${PROJECT_BINARY_DIR}/libgrandcanyonlook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libgrandcanyonlook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libgrandcanyonlook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBGRANDCANYONLOOK_BUILD_TESTS)
  if(NOT libgrandcanyonlook_unit_tests)
    message(STATUS "libgrandcanyonlook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
