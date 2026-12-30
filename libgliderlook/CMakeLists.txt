# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libgliderlook/libgliderlook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libgliderlook VERSION 0.1.0
  DESCRIPTION "The look Glider for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libgliderlook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBGLIDERLOOK_BUILD_TESTS "Build libgliderlook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBGLIDERLOOK_BUILD_API_DOCS "Add the target libgliderlook_api_docs (requires Doxygen)" OFF)
option(LIBGLIDERLOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBGLIDERLOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBGLIDERLOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libgliderlook.so.0.1 and
# SameMinorVersion during 0.x, libgliderlook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libgliderlook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libgliderlook_compatibility SameMinorVersion)
else()
  set(libgliderlook_soversion ${PROJECT_VERSION_MAJOR})
  set(libgliderlook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libgliderlook.a / libgliderlook.so, imported as gliderlook::gliderlook.
add_library(libgliderlook)
add_library(gliderlook::gliderlook ALIAS libgliderlook)
set_target_properties(libgliderlook PROPERTIES
  OUTPUT_NAME               gliderlook
  EXPORT_NAME               gliderlook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libgliderlookd.a next to libgliderlook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libgliderlook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libgliderlook/...> prefix.
generate_export_header(libgliderlook
  BASE_NAME        libgliderlook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libgliderlook/export.hpp)
configure_file(libgliderlook/version.hpp.in ${PROJECT_BINARY_DIR}/libgliderlook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libgliderlook_sources
  libgliderlook/glider_colors.cpp
  libgliderlook/glider_control_look.cpp
  libgliderlook/glider_control_look_containers.cpp
  libgliderlook/glider_control_look_lists.cpp
  libgliderlook/glider_drawing.cpp
  libgliderlook/glider_palette.cpp
  libgliderlook/glider_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libgliderlook
  PRIVATE
    ${libgliderlook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libgliderlook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libgliderlook/glider_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libgliderlook/export.hpp
      ${PROJECT_BINARY_DIR}/libgliderlook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libgliderlook/private/glider_colors.hpp
      libgliderlook/private/glider_control_look.hpp
      libgliderlook/private/glider_drawing.hpp
      libgliderlook/private/glider_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libgliderlook PUBLIC cxx_std_23)
target_link_libraries(libgliderlook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libgliderlook PUBLIC LIBGLIDERLOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-glider.so. It compiles the look's sources itself, since a shared
# libgliderlook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libgliderlook_plugin MODULE libgliderlook/glider_look_plugin.cpp ${libgliderlook_sources})
add_library(gliderlook::plugin ALIAS libgliderlook_plugin)
generate_export_header(libgliderlook_plugin
  BASE_NAME        libgliderlook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libgliderlook/private/plugin_export.hpp)
set_target_properties(libgliderlook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-glider
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libgliderlook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libgliderlook_plugin PRIVATE LIBGLIDERLOOK_STATIC_DEFINE)
target_compile_features(libgliderlook_plugin PRIVATE cxx_std_23)
target_link_libraries(libgliderlook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libgliderlook_type libgliderlook TYPE)
if(BUILD_TESTING AND LIBGLIDERLOOK_BUILD_TESTS AND libgliderlook_type STREQUAL "STATIC_LIBRARY")
  set(libgliderlook_unit_tests ON)
else()
  set(libgliderlook_unit_tests OFF)
endif()

# libgliderlook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libgliderlook/glider_colors.test.cpp -> target libgliderlook.glider_colors.test
function(libgliderlook_add_unit_test source)
  if(NOT libgliderlook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libgliderlook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libgliderlook_add_unit_test(libgliderlook/glider_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBGLIDERLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libgliderlook/glider_control_look.fuzz.cpp -> target
# libgliderlook.glider_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBGLIDERLOOK_FUZZING OR libgliderlook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libgliderlook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBGLIDERLOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libgliderlook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libgliderlook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libgliderlook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libgliderlook_add_fuzz_target(libgliderlook/glider_control_look.fuzz.cpp)
libgliderlook_add_fuzz_target(libgliderlook/glider_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBGLIDERLOOK_BUILD_API_DOCS)
  include(cmake/libgliderlook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libgliderlook libgliderlook_plugin EXPORT libgliderlook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libgliderlook-targets
  NAMESPACE   gliderlook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libgliderlook)
configure_package_config_file(cmake/libgliderlook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libgliderlook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libgliderlook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libgliderlook-config-version.cmake
  COMPATIBILITY ${libgliderlook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libgliderlook-config.cmake
    ${PROJECT_BINARY_DIR}/libgliderlook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libgliderlook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libgliderlook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBGLIDERLOOK_BUILD_TESTS)
  if(NOT libgliderlook_unit_tests)
    message(STATUS "libgliderlook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
