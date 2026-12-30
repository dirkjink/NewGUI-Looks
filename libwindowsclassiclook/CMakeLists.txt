# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libwindowsclassiclook/libwindowsclassiclook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libwindowsclassiclook VERSION 0.1.0
  DESCRIPTION "The classic look of Windows for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libwindowsclassiclook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBWINDOWSCLASSICLOOK_BUILD_TESTS "Build libwindowsclassiclook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBWINDOWSCLASSICLOOK_BUILD_API_DOCS "Add the target libwindowsclassiclook_api_docs (requires Doxygen)" OFF)
option(LIBWINDOWSCLASSICLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBWINDOWSCLASSICLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBWINDOWSCLASSICLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libwindowsclassiclook.so.0.1 and
# SameMinorVersion during 0.x, libwindowsclassiclook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libwindowsclassiclook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libwindowsclassiclook_compatibility SameMinorVersion)
else()
  set(libwindowsclassiclook_soversion ${PROJECT_VERSION_MAJOR})
  set(libwindowsclassiclook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libwindowsclassiclook.a / libwindowsclassiclook.so, imported as windowsclassiclook::windowsclassiclook.
add_library(libwindowsclassiclook)
add_library(windowsclassiclook::windowsclassiclook ALIAS libwindowsclassiclook)
set_target_properties(libwindowsclassiclook PROPERTIES
  OUTPUT_NAME               windowsclassiclook
  EXPORT_NAME               windowsclassiclook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libwindowsclassiclookd.a next to libwindowsclassiclook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libwindowsclassiclook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libwindowsclassiclook/...> prefix.
generate_export_header(libwindowsclassiclook
  BASE_NAME        libwindowsclassiclook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libwindowsclassiclook/export.hpp)
configure_file(libwindowsclassiclook/version.hpp.in ${PROJECT_BINARY_DIR}/libwindowsclassiclook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libwindowsclassiclook_sources
  libwindowsclassiclook/windows_classic_colors.cpp
  libwindowsclassiclook/windows_classic_control_look.cpp
  libwindowsclassiclook/windows_classic_control_look_containers.cpp
  libwindowsclassiclook/windows_classic_control_look_lists.cpp
  libwindowsclassiclook/windows_classic_drawing.cpp
  libwindowsclassiclook/windows_classic_palette.cpp
  libwindowsclassiclook/windows_classic_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libwindowsclassiclook
  PRIVATE
    ${libwindowsclassiclook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libwindowsclassiclook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libwindowsclassiclook/windows_classic_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libwindowsclassiclook/export.hpp
      ${PROJECT_BINARY_DIR}/libwindowsclassiclook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libwindowsclassiclook/private/windows_classic_colors.hpp
      libwindowsclassiclook/private/windows_classic_control_look.hpp
      libwindowsclassiclook/private/windows_classic_drawing.hpp
      libwindowsclassiclook/private/windows_classic_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libwindowsclassiclook PUBLIC cxx_std_23)
target_link_libraries(libwindowsclassiclook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libwindowsclassiclook PUBLIC LIBWINDOWSCLASSICLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-windows-classic.so. It compiles the look's sources itself, since a shared
# libwindowsclassiclook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libwindowsclassiclook_plugin MODULE libwindowsclassiclook/windows_classic_look_plugin.cpp ${libwindowsclassiclook_sources})
add_library(windowsclassiclook::plugin ALIAS libwindowsclassiclook_plugin)
generate_export_header(libwindowsclassiclook_plugin
  BASE_NAME        libwindowsclassiclook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libwindowsclassiclook/private/plugin_export.hpp)
set_target_properties(libwindowsclassiclook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-windows-classic
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libwindowsclassiclook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libwindowsclassiclook_plugin PRIVATE LIBWINDOWSCLASSICLOOK_STATIC_DEFINE)
target_compile_features(libwindowsclassiclook_plugin PRIVATE cxx_std_23)
target_link_libraries(libwindowsclassiclook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libwindowsclassiclook_type libwindowsclassiclook TYPE)
if(BUILD_TESTING AND LIBWINDOWSCLASSICLOOK_BUILD_TESTS AND libwindowsclassiclook_type STREQUAL "STATIC_LIBRARY")
  set(libwindowsclassiclook_unit_tests ON)
else()
  set(libwindowsclassiclook_unit_tests OFF)
endif()

# libwindowsclassiclook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libwindowsclassiclook/windows_classic_colors.test.cpp -> target libwindowsclassiclook.windows_classic_colors.test
function(libwindowsclassiclook_add_unit_test source)
  if(NOT libwindowsclassiclook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libwindowsclassiclook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libwindowsclassiclook_add_unit_test(libwindowsclassiclook/windows_classic_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBWINDOWSCLASSICLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libwindowsclassiclook/windows_classic_control_look.fuzz.cpp -> target
# libwindowsclassiclook.windows_classic_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBWINDOWSCLASSICLOOK_FUZZING OR libwindowsclassiclook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libwindowsclassiclook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBWINDOWSCLASSICLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libwindowsclassiclook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libwindowsclassiclook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libwindowsclassiclook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libwindowsclassiclook_add_fuzz_target(libwindowsclassiclook/windows_classic_control_look.fuzz.cpp)
libwindowsclassiclook_add_fuzz_target(libwindowsclassiclook/windows_classic_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBWINDOWSCLASSICLOOK_BUILD_API_DOCS)
  include(cmake/libwindowsclassiclook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libwindowsclassiclook libwindowsclassiclook_plugin EXPORT libwindowsclassiclook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libwindowsclassiclook-targets
  NAMESPACE   windowsclassiclook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libwindowsclassiclook)
configure_package_config_file(cmake/libwindowsclassiclook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libwindowsclassiclook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libwindowsclassiclook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libwindowsclassiclook-config-version.cmake
  COMPATIBILITY ${libwindowsclassiclook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libwindowsclassiclook-config.cmake
    ${PROJECT_BINARY_DIR}/libwindowsclassiclook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libwindowsclassiclook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libwindowsclassiclook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBWINDOWSCLASSICLOOK_BUILD_TESTS)
  if(NOT libwindowsclassiclook_unit_tests)
    message(STATUS "libwindowsclassiclook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
