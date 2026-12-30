# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libmaterialook/libmaterialook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libmaterialook VERSION 0.1.0
  DESCRIPTION "Materia, the look of the theme Materia, for NewGUI"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libmaterialook in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBMATERIALOOK_BUILD_TESTS "Build libmaterialook unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBMATERIALOOK_BUILD_API_DOCS "Add the target libmaterialook_api_docs (requires Doxygen)" OFF)
option(LIBMATERIALOOK_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBMATERIALOOK_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBMATERIALOOK_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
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
# the installed package's compatibility follow that: libmaterialook.so.0.1 and
# SameMinorVersion during 0.x, libmaterialook.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libmaterialook_soversion 0.${PROJECT_VERSION_MINOR})
  set(libmaterialook_compatibility SameMinorVersion)
else()
  set(libmaterialook_soversion ${PROJECT_VERSION_MAJOR})
  set(libmaterialook_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libmaterialook.a / libmaterialook.so, imported as materialook::materialook.
add_library(libmaterialook)
add_library(materialook::materialook ALIAS libmaterialook)
set_target_properties(libmaterialook PROPERTIES
  OUTPUT_NAME               materialook
  EXPORT_NAME               materialook
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libmaterialookd.a next to libmaterialook.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libmaterialook_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libmaterialook/...> prefix.
generate_export_header(libmaterialook
  BASE_NAME        libmaterialook
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libmaterialook/export.hpp)
configure_file(libmaterialook/version.hpp.in ${PROJECT_BINARY_DIR}/libmaterialook/version.hpp @ONLY)

# The look's sources, compiled into the library and once more into the plugin
# below.
set(libmaterialook_sources
  libmaterialook/materia_colors.cpp
  libmaterialook/materia_control_look.cpp
  libmaterialook/materia_control_look_containers.cpp
  libmaterialook/materia_control_look_lists.cpp
  libmaterialook/materia_drawing.cpp
  libmaterialook/materia_palette.cpp
  libmaterialook/materia_window_decorator.cpp)

# All file sets are created here, in the package root, with explicit base dirs.
target_sources(libmaterialook
  PRIVATE
    ${libmaterialook_sources}
  # Public API. Base dir is the package root, so the include path is
  # <libmaterialook/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libmaterialook/materia_look.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libmaterialook/export.hpp
      ${PROJECT_BINARY_DIR}/libmaterialook/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libmaterialook/private/materia_colors.hpp
      libmaterialook/private/materia_control_look.hpp
      libmaterialook/private/materia_drawing.hpp
      libmaterialook/private/materia_window_decorator.hpp)

# NewGUI's headers use C++23, and the public header includes them.
target_compile_features(libmaterialook PUBLIC cxx_std_23)
target_link_libraries(libmaterialook PUBLIC ngui::ngui)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libmaterialook PUBLIC LIBMATERIALOOK_STATIC_DEFINE)
endif()

# --- Look plugin ------------------------------------------------------------------
# The same look for LookRegistry::load_plugin() and load_plugins():
# ngui-look-materia.so. It compiles the look's sources itself, since a shared
# libmaterialook exports only the public API, and exports only the plugin's
# functions, with an export macro of its own.
add_library(libmaterialook_plugin MODULE libmaterialook/materia_look_plugin.cpp ${libmaterialook_sources})
add_library(materialook::plugin ALIAS libmaterialook_plugin)
generate_export_header(libmaterialook_plugin
  BASE_NAME        libmaterialook_plugin
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libmaterialook/private/plugin_export.hpp)
set_target_properties(libmaterialook_plugin PROPERTIES
  OUTPUT_NAME               ngui-look-materia
  EXPORT_NAME               plugin
  PREFIX                    ""
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
target_include_directories(libmaterialook_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
target_compile_definitions(libmaterialook_plugin PRIVATE LIBMATERIALOOK_STATIC_DEFINE)
target_compile_features(libmaterialook_plugin PRIVATE cxx_std_23)
target_link_libraries(libmaterialook_plugin PRIVATE ngui::ngui)

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libmaterialook_type libmaterialook TYPE)
if(BUILD_TESTING AND LIBMATERIALOOK_BUILD_TESTS AND libmaterialook_type STREQUAL "STATIC_LIBRARY")
  set(libmaterialook_unit_tests ON)
else()
  set(libmaterialook_unit_tests OFF)
endif()

# libmaterialook_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libmaterialook/materia_colors.test.cpp -> target libmaterialook.materia_colors.test
function(libmaterialook_add_unit_test source)
  if(NOT libmaterialook_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libmaterialook)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libmaterialook_add_unit_test(libmaterialook/materia_colors.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   lookcommon::fuzz_main, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBMATERIALOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libmaterialook/materia_control_look.fuzz.cpp -> target
# libmaterialook.materia_control_look.fuzz
# The drivers of the targets are those of all looks (liblookcommon), which only
# the fuzz targets need.
if((LIBMATERIALOOK_FUZZING OR libmaterialook_unit_tests) AND NOT TARGET lookcommon::testing)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()
function(libmaterialook_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBMATERIALOOK_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libmaterialook lookcommon::testing)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libmaterialook_unit_tests)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libmaterialook lookcommon::testing lookcommon::fuzz_main)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libmaterialook_add_fuzz_target(libmaterialook/materia_control_look.fuzz.cpp)
libmaterialook_add_fuzz_target(libmaterialook/materia_window_decorator.fuzz.cpp)

# --- API reference ----------------------------------------------------------------
if(LIBMATERIALOOK_BUILD_API_DOCS)
  include(cmake/libmaterialook-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
# The plugin goes next to the library: loaded, not linked, its target only
# names the file.
install(TARGETS libmaterialook libmaterialook_plugin EXPORT libmaterialook-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libmaterialook-targets
  NAMESPACE   materialook::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libmaterialook)
configure_package_config_file(cmake/libmaterialook-config.cmake.in
  ${PROJECT_BINARY_DIR}/libmaterialook-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libmaterialook)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libmaterialook-config-version.cmake
  COMPATIBILITY ${libmaterialook_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libmaterialook-config.cmake
    ${PROJECT_BINARY_DIR}/libmaterialook-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libmaterialook)
install(FILES LICENSE
  DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libmaterialook)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBMATERIALOOK_BUILD_TESTS)
  if(NOT libmaterialook_unit_tests)
    message(STATUS "libmaterialook: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
