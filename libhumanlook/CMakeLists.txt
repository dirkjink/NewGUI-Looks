# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libhumanlook/libhumanlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libhumanlook VERSION 0.1.0
  DESCRIPTION "The look Human of Ubuntu for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libhumanlook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBHUMANLOOK_BUILD_TESTS "Build libhumanlook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBHUMANLOOK_BUILD_API_DOCS "Add the target libhumanlook_api_docs (requires Doxygen)" OFF)
option(LIBHUMANLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBHUMANLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBHUMANLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libhumanlook.so.0.1 and
# SameMinorVersion during 0.x, libhumanlook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libhumanlook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libhumanlook_compatibility SameMinorVersion)
else()
  set(libhumanlook_soversion ${PROJECT_VERSION_MAJOR})
  set(libhumanlook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libhumanlook.a / libhumanlook.so, imported as humanlook::humanlook.
add_library(libhumanlook)
add_library(humanlook::humanlook ALIAS libhumanlook)
set_target_properties(libhumanlook PROPERTIES
  OUTPUT_NAME               humanlook
  EXPORT_NAME               humanlook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libhumanlookd.a next to libhumanlook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libhumanlook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libhumanlook/...> prefix.
generate_export_header(libhumanlook
  BASE_NAME        libhumanlook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libhumanlook/export.hpp)
configure_file(libhumanlook/version.hpp.in ${PROJECT_BINARY_DIR}/libhumanlook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libhumanlook_sources
  libhumanlook/human_colors.cpp
  libhumanlook/human_control_look.cpp
  libhumanlook/human_control_look_containers.cpp
  libhumanlook/human_control_look_lists.cpp
  libhumanlook/human_drawing.cpp
  libhumanlook/human_palette.cpp
  libhumanlook/human_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libhumanlook
  PRIVATE
    ${libhumanlook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libhumanlook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libhumanlook/human_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libhumanlook/export.hpp
      ${PROJECT_BINARY_DIR}/libhumanlook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libhumanlook/private/human_colors.hpp
      libhumanlook/private/human_control_look.hpp
      libhumanlook/private/human_drawing.hpp
      libhumanlook/private/human_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libhumanlook PUBLIC cxx_std_23)
target_link_libraries(libhumanlook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libhumanlook PUBLIC LIBHUMANLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-human.so. It compiles the look's sources itself, since a shared
# libhumanlook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libhumanlook_plugin MODULE libhumanlook/human_look_plugin.cpp ${libhumanlook_sources})
add_library(humanlook::plugin ALIAS libhumanlook_plugin)
generate_export_header(libhumanlook_plugin
  BASE_NAME        libhumanlook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libhumanlook/private/plugin_export.hpp)
set_target_properties(libhumanlook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-human
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libhumanlook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libhumanlook_plugin PRIVATE LIBHUMANLOOK_STATIC_DEFINE)
target_compile_features(libhumanlook_plugin PRIVATE cxx_std_23)
target_link_libraries(libhumanlook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libhumanlook_type libhumanlook TYPE)
if(BUILD_TESTING AND LIBHUMANLOOK_BUILD_TESTS AND libhumanlook_type STREQUAL "STATIC_LIBRARY")
  set(libhumanlook_unit_tests ON)
else()
  set(libhumanlook_unit_tests OFF)
endif()

# libhumanlook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libhumanlook/human_colors.test.cpp -> target libhumanlook.human_colors.test
function(libhumanlook_add_unit_test source)
  if(NOT libhumanlook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libhumanlook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libhumanlook_add_unit_test(libhumanlook/human_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBHUMANLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libhumanlook/human_control_look.fuzz.cpp -> target
# libhumanlook.human_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBHUMANLOOK_FUZZING OR libhumanlook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libhumanlook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBHUMANLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libhumanlook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libhumanlook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libhumanlook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libhumanlook_add_fuzz_target(libhumanlook/human_control_look.fuzz.cpp)
libhumanlook_add_fuzz_target(libhumanlook/human_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBHUMANLOOK_BUILD_API_DOCS)
  include(cmake/libhumanlook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libhumanlook libhumanlook_plugin EXPORT libhumanlook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libhumanlook-targets
  NAMESPACE   humanlook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libhumanlook)
configure_package_config_file(cmake/libhumanlook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libhumanlook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libhumanlook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libhumanlook-config-version.cmake
  COMPATIBILITY ${libhumanlook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libhumanlook-config.cmake
    ${PROJECT_BINARY_DIR}/libhumanlook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libhumanlook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libhumanlook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBHUMANLOOK_BUILD_TESTS)
  if(NOT libhumanlook_unit_tests)
    message(STATUS "libhumanlook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
