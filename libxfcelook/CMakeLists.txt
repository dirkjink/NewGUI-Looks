# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libxfcelook/libxfcelook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libxfcelook VERSION 0.1.0
  DESCRIPTION "The look Xfce for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libxfcelook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBXFCELOOK_BUILD_TESTS "Build libxfcelook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBXFCELOOK_BUILD_API_DOCS "Add the target libxfcelook_api_docs (requires Doxygen)" OFF)
option(LIBXFCELOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBXFCELOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBXFCELOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libxfcelook.so.0.1 and
# SameMinorVersion during 0.x, libxfcelook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libxfcelook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libxfcelook_compatibility SameMinorVersion)
else()
  set(libxfcelook_soversion ${PROJECT_VERSION_MAJOR})
  set(libxfcelook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libxfcelook.a / libxfcelook.so, imported as xfcelook::xfcelook.
add_library(libxfcelook)
add_library(xfcelook::xfcelook ALIAS libxfcelook)
set_target_properties(libxfcelook PROPERTIES
  OUTPUT_NAME               xfcelook
  EXPORT_NAME               xfcelook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libxfcelookd.a next to libxfcelook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libxfcelook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libxfcelook/...> prefix.
generate_export_header(libxfcelook
  BASE_NAME        libxfcelook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libxfcelook/export.hpp)
configure_file(libxfcelook/version.hpp.in ${PROJECT_BINARY_DIR}/libxfcelook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libxfcelook_sources
  libxfcelook/xfce_colors.cpp
  libxfcelook/xfce_control_look.cpp
  libxfcelook/xfce_control_look_containers.cpp
  libxfcelook/xfce_control_look_lists.cpp
  libxfcelook/xfce_drawing.cpp
  libxfcelook/xfce_palette.cpp
  libxfcelook/xfce_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libxfcelook
  PRIVATE
    ${libxfcelook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libxfcelook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libxfcelook/xfce_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libxfcelook/export.hpp
      ${PROJECT_BINARY_DIR}/libxfcelook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libxfcelook/private/xfce_colors.hpp
      libxfcelook/private/xfce_control_look.hpp
      libxfcelook/private/xfce_drawing.hpp
      libxfcelook/private/xfce_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libxfcelook PUBLIC cxx_std_23)
target_link_libraries(libxfcelook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libxfcelook PUBLIC LIBXFCELOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-xfce.so. It compiles the look's sources itself, since a shared
# libxfcelook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libxfcelook_plugin MODULE libxfcelook/xfce_look_plugin.cpp ${libxfcelook_sources})
add_library(xfcelook::plugin ALIAS libxfcelook_plugin)
generate_export_header(libxfcelook_plugin
  BASE_NAME        libxfcelook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libxfcelook/private/plugin_export.hpp)
set_target_properties(libxfcelook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-xfce
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libxfcelook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libxfcelook_plugin PRIVATE LIBXFCELOOK_STATIC_DEFINE)
target_compile_features(libxfcelook_plugin PRIVATE cxx_std_23)
target_link_libraries(libxfcelook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libxfcelook_type libxfcelook TYPE)
if(BUILD_TESTING AND LIBXFCELOOK_BUILD_TESTS AND libxfcelook_type STREQUAL "STATIC_LIBRARY")
  set(libxfcelook_unit_tests ON)
else()
  set(libxfcelook_unit_tests OFF)
endif()

# libxfcelook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libxfcelook/xfce_colors.test.cpp -> target libxfcelook.xfce_colors.test
function(libxfcelook_add_unit_test source)
  if(NOT libxfcelook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libxfcelook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libxfcelook_add_unit_test(libxfcelook/xfce_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBXFCELOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libxfcelook/xfce_control_look.fuzz.cpp -> target
# libxfcelook.xfce_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBXFCELOOK_FUZZING OR libxfcelook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libxfcelook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBXFCELOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libxfcelook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libxfcelook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libxfcelook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libxfcelook_add_fuzz_target(libxfcelook/xfce_control_look.fuzz.cpp)
libxfcelook_add_fuzz_target(libxfcelook/xfce_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBXFCELOOK_BUILD_API_DOCS)
  include(cmake/libxfcelook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libxfcelook libxfcelook_plugin EXPORT libxfcelook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libxfcelook-targets
  NAMESPACE   xfcelook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libxfcelook)
configure_package_config_file(cmake/libxfcelook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libxfcelook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libxfcelook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libxfcelook-config-version.cmake
  COMPATIBILITY ${libxfcelook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libxfcelook-config.cmake
    ${PROJECT_BINARY_DIR}/libxfcelook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libxfcelook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libxfcelook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBXFCELOOK_BUILD_TESTS)
  if(NOT libxfcelook_unit_tests)
    message(STATUS "libxfcelook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
