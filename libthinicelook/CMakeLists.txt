# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libthinicelook/libthinicelook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libthinicelook VERSION 0.1.0
  DESCRIPTION "The look ThinIce for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libthinicelook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBTHINICELOOK_BUILD_TESTS "Build libthinicelook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBTHINICELOOK_BUILD_API_DOCS "Add the target libthinicelook_api_docs (requires Doxygen)" OFF)
option(LIBTHINICELOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBTHINICELOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBTHINICELOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libthinicelook.so.0.1 and
# SameMinorVersion during 0.x, libthinicelook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libthinicelook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libthinicelook_compatibility SameMinorVersion)
else()
  set(libthinicelook_soversion ${PROJECT_VERSION_MAJOR})
  set(libthinicelook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libthinicelook.a / libthinicelook.so, imported as thinicelook::thinicelook.
add_library(libthinicelook)
add_library(thinicelook::thinicelook ALIAS libthinicelook)
set_target_properties(libthinicelook PROPERTIES
  OUTPUT_NAME               thinicelook
  EXPORT_NAME               thinicelook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libthinicelookd.a next to libthinicelook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libthinicelook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libthinicelook/...> prefix.
generate_export_header(libthinicelook
  BASE_NAME        libthinicelook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libthinicelook/export.hpp)
configure_file(libthinicelook/version.hpp.in ${PROJECT_BINARY_DIR}/libthinicelook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libthinicelook_sources
  libthinicelook/thinice_colors.cpp
  libthinicelook/thinice_control_look.cpp
  libthinicelook/thinice_control_look_containers.cpp
  libthinicelook/thinice_control_look_lists.cpp
  libthinicelook/thinice_drawing.cpp
  libthinicelook/thinice_palette.cpp
  libthinicelook/thinice_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libthinicelook
  PRIVATE
    ${libthinicelook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libthinicelook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libthinicelook/thinice_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libthinicelook/export.hpp
      ${PROJECT_BINARY_DIR}/libthinicelook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libthinicelook/private/thinice_colors.hpp
      libthinicelook/private/thinice_control_look.hpp
      libthinicelook/private/thinice_drawing.hpp
      libthinicelook/private/thinice_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libthinicelook PUBLIC cxx_std_23)
target_link_libraries(libthinicelook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libthinicelook PUBLIC LIBTHINICELOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-thinice.so. It compiles the look's sources itself, since a shared
# libthinicelook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libthinicelook_plugin MODULE libthinicelook/thinice_look_plugin.cpp ${libthinicelook_sources})
add_library(thinicelook::plugin ALIAS libthinicelook_plugin)
generate_export_header(libthinicelook_plugin
  BASE_NAME        libthinicelook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libthinicelook/private/plugin_export.hpp)
set_target_properties(libthinicelook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-thinice
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libthinicelook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libthinicelook_plugin PRIVATE LIBTHINICELOOK_STATIC_DEFINE)
target_compile_features(libthinicelook_plugin PRIVATE cxx_std_23)
target_link_libraries(libthinicelook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libthinicelook_type libthinicelook TYPE)
if(BUILD_TESTING AND LIBTHINICELOOK_BUILD_TESTS AND libthinicelook_type STREQUAL "STATIC_LIBRARY")
  set(libthinicelook_unit_tests ON)
else()
  set(libthinicelook_unit_tests OFF)
endif()

# libthinicelook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libthinicelook/thinice_colors.test.cpp -> target libthinicelook.thinice_colors.test
function(libthinicelook_add_unit_test source)
  if(NOT libthinicelook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libthinicelook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libthinicelook_add_unit_test(libthinicelook/thinice_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBTHINICELOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libthinicelook/thinice_control_look.fuzz.cpp -> target
# libthinicelook.thinice_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBTHINICELOOK_FUZZING OR libthinicelook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libthinicelook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBTHINICELOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libthinicelook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libthinicelook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libthinicelook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libthinicelook_add_fuzz_target(libthinicelook/thinice_control_look.fuzz.cpp)
libthinicelook_add_fuzz_target(libthinicelook/thinice_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBTHINICELOOK_BUILD_API_DOCS)
  include(cmake/libthinicelook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libthinicelook libthinicelook_plugin EXPORT libthinicelook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libthinicelook-targets
  NAMESPACE   thinicelook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libthinicelook)
configure_package_config_file(cmake/libthinicelook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libthinicelook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libthinicelook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libthinicelook-config-version.cmake
  COMPATIBILITY ${libthinicelook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libthinicelook-config.cmake
    ${PROJECT_BINARY_DIR}/libthinicelook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libthinicelook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libthinicelook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBTHINICELOOK_BUILD_TESTS)
  if(NOT libthinicelook_unit_tests)
    message(STATUS "libthinicelook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
