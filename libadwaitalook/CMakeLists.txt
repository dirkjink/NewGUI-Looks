# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libadwaitalook/libadwaitalook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libadwaitalook VERSION 0.1.0
  DESCRIPTION "Adwaita, the look of the GNOME desktop, for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libadwaitalook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBADWAITALOOK_BUILD_TESTS "Build libadwaitalook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBADWAITALOOK_BUILD_API_DOCS "Add the target libadwaitalook_api_docs (requires Doxygen)" OFF)
option(LIBADWAITALOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBADWAITALOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBADWAITALOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libadwaitalook.so.0.1 and
# SameMinorVersion during 0.x, libadwaitalook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libadwaitalook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libadwaitalook_compatibility SameMinorVersion)
else()
  set(libadwaitalook_soversion ${PROJECT_VERSION_MAJOR})
  set(libadwaitalook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libadwaitalook.a / libadwaitalook.so, imported as adwaitalook::adwaitalook.
add_library(libadwaitalook)
add_library(adwaitalook::adwaitalook ALIAS libadwaitalook)
set_target_properties(libadwaitalook PROPERTIES
  OUTPUT_NAME               adwaitalook
  EXPORT_NAME               adwaitalook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libadwaitalookd.a next to libadwaitalook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libadwaitalook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libadwaitalook/...> prefix.
generate_export_header(libadwaitalook
  BASE_NAME        libadwaitalook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libadwaitalook/export.hpp)
configure_file(libadwaitalook/version.hpp.in ${PROJECT_BINARY_DIR}/libadwaitalook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libadwaitalook_sources
  libadwaitalook/adwaita_colors.cpp
  libadwaitalook/adwaita_control_look.cpp
  libadwaitalook/adwaita_control_look_containers.cpp
  libadwaitalook/adwaita_control_look_lists.cpp
  libadwaitalook/adwaita_drawing.cpp
  libadwaitalook/adwaita_palette.cpp
  libadwaitalook/adwaita_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libadwaitalook
  PRIVATE
    ${libadwaitalook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libadwaitalook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libadwaitalook/adwaita_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libadwaitalook/export.hpp
      ${PROJECT_BINARY_DIR}/libadwaitalook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libadwaitalook/private/adwaita_colors.hpp
      libadwaitalook/private/adwaita_control_look.hpp
      libadwaitalook/private/adwaita_drawing.hpp
      libadwaitalook/private/adwaita_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libadwaitalook PUBLIC cxx_std_23)
target_link_libraries(libadwaitalook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libadwaitalook PUBLIC LIBADWAITALOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-adwaita.so. It compiles the look's sources itself, since a shared
# libadwaitalook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libadwaitalook_plugin MODULE libadwaitalook/adwaita_look_plugin.cpp ${libadwaitalook_sources})
add_library(adwaitalook::plugin ALIAS libadwaitalook_plugin)
generate_export_header(libadwaitalook_plugin
  BASE_NAME        libadwaitalook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libadwaitalook/private/plugin_export.hpp)
set_target_properties(libadwaitalook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-adwaita
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libadwaitalook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libadwaitalook_plugin PRIVATE LIBADWAITALOOK_STATIC_DEFINE)
target_compile_features(libadwaitalook_plugin PRIVATE cxx_std_23)
target_link_libraries(libadwaitalook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libadwaitalook_type libadwaitalook TYPE)
if(BUILD_TESTING AND LIBADWAITALOOK_BUILD_TESTS AND libadwaitalook_type STREQUAL "STATIC_LIBRARY")
  set(libadwaitalook_unit_tests ON)
else()
  set(libadwaitalook_unit_tests OFF)
endif()

# libadwaitalook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libadwaitalook/adwaita_colors.test.cpp -> target libadwaitalook.adwaita_colors.test
function(libadwaitalook_add_unit_test source)
  if(NOT libadwaitalook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libadwaitalook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libadwaitalook_add_unit_test(libadwaitalook/adwaita_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBADWAITALOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libadwaitalook/adwaita_control_look.fuzz.cpp -> target
# libadwaitalook.adwaita_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBADWAITALOOK_FUZZING OR libadwaitalook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libadwaitalook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBADWAITALOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libadwaitalook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libadwaitalook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libadwaitalook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libadwaitalook_add_fuzz_target(libadwaitalook/adwaita_control_look.fuzz.cpp)
libadwaitalook_add_fuzz_target(libadwaitalook/adwaita_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBADWAITALOOK_BUILD_API_DOCS)
  include(cmake/libadwaitalook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libadwaitalook libadwaitalook_plugin EXPORT libadwaitalook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libadwaitalook-targets
  NAMESPACE   adwaitalook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libadwaitalook)
configure_package_config_file(cmake/libadwaitalook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libadwaitalook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libadwaitalook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libadwaitalook-config-version.cmake
  COMPATIBILITY ${libadwaitalook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libadwaitalook-config.cmake
    ${PROJECT_BINARY_DIR}/libadwaitalook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libadwaitalook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libadwaitalook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBADWAITALOOK_BUILD_TESTS)
  if(NOT libadwaitalook_unit_tests)
    message(STATUS "libadwaitalook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
