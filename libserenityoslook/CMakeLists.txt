# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libserenityoslook/libserenityoslook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libserenityoslook VERSION 0.1.0
  DESCRIPTION "The look of SerenityOS for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libserenityoslook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBSERENITYOSLOOK_BUILD_TESTS "Build libserenityoslook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBSERENITYOSLOOK_BUILD_API_DOCS "Add the target libserenityoslook_api_docs (requires Doxygen)" OFF)
option(LIBSERENITYOSLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBSERENITYOSLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBSERENITYOSLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libserenityoslook.so.0.1 and
# SameMinorVersion during 0.x, libserenityoslook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libserenityoslook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libserenityoslook_compatibility SameMinorVersion)
else()
  set(libserenityoslook_soversion ${PROJECT_VERSION_MAJOR})
  set(libserenityoslook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libserenityoslook.a / libserenityoslook.so, imported as serenityoslook::serenityoslook.
add_library(libserenityoslook)
add_library(serenityoslook::serenityoslook ALIAS libserenityoslook)
set_target_properties(libserenityoslook PROPERTIES
  OUTPUT_NAME               serenityoslook
  EXPORT_NAME               serenityoslook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libserenityoslookd.a next to libserenityoslook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libserenityoslook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libserenityoslook/...> prefix.
generate_export_header(libserenityoslook
  BASE_NAME        libserenityoslook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libserenityoslook/export.hpp)
configure_file(libserenityoslook/version.hpp.in ${PROJECT_BINARY_DIR}/libserenityoslook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libserenityoslook_sources
  libserenityoslook/serenityos_colors.cpp
  libserenityoslook/serenityos_control_look.cpp
  libserenityoslook/serenityos_control_look_containers.cpp
  libserenityoslook/serenityos_control_look_lists.cpp
  libserenityoslook/serenityos_drawing.cpp
  libserenityoslook/serenityos_palette.cpp
  libserenityoslook/serenityos_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libserenityoslook
  PRIVATE
    ${libserenityoslook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libserenityoslook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libserenityoslook/serenityos_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libserenityoslook/export.hpp
      ${PROJECT_BINARY_DIR}/libserenityoslook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libserenityoslook/private/serenityos_colors.hpp
      libserenityoslook/private/serenityos_control_look.hpp
      libserenityoslook/private/serenityos_drawing.hpp
      libserenityoslook/private/serenityos_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libserenityoslook PUBLIC cxx_std_23)
target_link_libraries(libserenityoslook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libserenityoslook PUBLIC LIBSERENITYOSLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-serenityos.so. It compiles the look's sources itself, since a shared
# libserenityoslook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libserenityoslook_plugin MODULE libserenityoslook/serenityos_look_plugin.cpp ${libserenityoslook_sources})
add_library(serenityoslook::plugin ALIAS libserenityoslook_plugin)
generate_export_header(libserenityoslook_plugin
  BASE_NAME        libserenityoslook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libserenityoslook/private/plugin_export.hpp)
set_target_properties(libserenityoslook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-serenityos
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libserenityoslook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libserenityoslook_plugin PRIVATE LIBSERENITYOSLOOK_STATIC_DEFINE)
target_compile_features(libserenityoslook_plugin PRIVATE cxx_std_23)
target_link_libraries(libserenityoslook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libserenityoslook_type libserenityoslook TYPE)
if(BUILD_TESTING AND LIBSERENITYOSLOOK_BUILD_TESTS AND libserenityoslook_type STREQUAL "STATIC_LIBRARY")
  set(libserenityoslook_unit_tests ON)
else()
  set(libserenityoslook_unit_tests OFF)
endif()

# libserenityoslook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libserenityoslook/serenityos_colors.test.cpp -> target libserenityoslook.serenityos_colors.test
function(libserenityoslook_add_unit_test source)
  if(NOT libserenityoslook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libserenityoslook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libserenityoslook_add_unit_test(libserenityoslook/serenityos_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBSERENITYOSLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libserenityoslook/serenityos_control_look.fuzz.cpp -> target
# libserenityoslook.serenityos_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBSERENITYOSLOOK_FUZZING OR libserenityoslook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libserenityoslook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBSERENITYOSLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libserenityoslook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libserenityoslook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libserenityoslook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libserenityoslook_add_fuzz_target(libserenityoslook/serenityos_control_look.fuzz.cpp)
libserenityoslook_add_fuzz_target(libserenityoslook/serenityos_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBSERENITYOSLOOK_BUILD_API_DOCS)
  include(cmake/libserenityoslook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libserenityoslook libserenityoslook_plugin EXPORT libserenityoslook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libserenityoslook-targets
  NAMESPACE   serenityoslook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libserenityoslook)
configure_package_config_file(cmake/libserenityoslook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libserenityoslook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libserenityoslook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libserenityoslook-config-version.cmake
  COMPATIBILITY ${libserenityoslook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libserenityoslook-config.cmake
    ${PROJECT_BINARY_DIR}/libserenityoslook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libserenityoslook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libserenityoslook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBSERENITYOSLOOK_BUILD_TESTS)
  if(NOT libserenityoslook_unit_tests)
    message(STATUS "libserenityoslook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
