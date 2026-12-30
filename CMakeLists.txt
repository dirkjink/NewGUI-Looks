# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# Workspace (superbuild): composes independent packages. Each package below
# also builds on its own; nothing here is required by them.
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then use a preset: cmake --preset dev")
endif()
# The workspace version is the release version: the tag vX.Y.Z and
# "version-semver" in vcpkg.json must match it (.github/workflows/release.yml,
# rule REL-2). The packages keep their
# own versions in their project() calls. Both languages, because the presets
# set the flags of both; a package enables only the ones it uses.
project(yarulook-workspace VERSION 0.1.0 LANGUAGES C CXX)

include(CTest)

# The package enables its tests by default only when top-level; in the
# workspace we want them.
set(LIBYARULOOK_BUILD_TESTS ON)
set(LIBADWAITALOOK_BUILD_TESTS ON)
set(LIBBREEZELOOK_BUILD_TESTS ON)
set(LIBMINTLOOK_BUILD_TESTS ON)
set(LIBELEMENTARYLOOK_BUILD_TESTS ON)
set(LIBCOSMICLOOK_BUILD_TESTS ON)
set(LIBGREYBIRDLOOK_BUILD_TESTS ON)
set(LIBDEEPINLOOK_BUILD_TESTS ON)
set(LIBUKUILOOK_BUILD_TESTS ON)
set(LIBENLIGHTENMENTLOOK_BUILD_TESTS ON)
set(LIBARCLOOK_BUILD_TESTS ON)
set(LIBMATERIALOOK_BUILD_TESTS ON)
set(LIBNUMIXLOOK_BUILD_TESTS ON)
set(LIBAMBIANCELOOK_BUILD_TESTS ON)
set(LIBCLEARLOOKSLOOK_BUILD_TESTS ON)
set(LIBOXYGENLOOK_BUILD_TESTS ON)
set(LIBMOTIFLOOK_BUILD_TESTS ON)
set(LIBNEXTSTEPLOOK_BUILD_TESTS ON)
set(LIBATHENALOOK_BUILD_TESTS ON)
set(LIBFVWMLOOK_BUILD_TESTS ON)
set(LIBCTWMLOOK_BUILD_TESTS ON)
set(LIBWINDOWSCLASSICLOOK_BUILD_TESTS ON)
set(LIBOS2WARPLOOK_BUILD_TESTS ON)
set(LIBOPENLOOKLOOK_BUILD_TESTS ON)
set(LIBRISCOSLOOK_BUILD_TESTS ON)
set(LIBWORKBENCHLOOK_BUILD_TESTS ON)
set(LIBGEMLOOK_BUILD_TESTS ON)
set(LIBMETALLOOK_BUILD_TESTS ON)
set(LIBFUSIONLOOK_BUILD_TESTS ON)
set(LIBPLASTIKLOOK_BUILD_TESTS ON)
set(LIBKERAMIKLOOK_BUILD_TESTS ON)
set(LIBPLAN9LOOK_BUILD_TESTS ON)
set(LIBBLUECURVELOOK_BUILD_TESTS ON)
set(LIBSERENITYOSLOOK_BUILD_TESTS ON)
set(LIBNIMBUSLOOK_BUILD_TESTS ON)
set(LIBINDUSTRIALLOOK_BUILD_TESTS ON)
set(LIBXFCELOOK_BUILD_TESTS ON)
set(LIBRALEIGHLOOK_BUILD_TESTS ON)
set(LIBQTCURVELOOK_BUILD_TESTS ON)
set(LIBKDE2LOOK_BUILD_TESTS ON)
set(LIBHUMANLOOK_BUILD_TESTS ON)
set(LIBCRUXLOOK_BUILD_TESTS ON)
set(LIBKDE1LOOK_BUILD_TESTS ON)
set(LIBMISTLOOK_BUILD_TESTS ON)
set(LIBTHINICELOOK_BUILD_TESTS ON)
set(LIBICEWMLOOK_BUILD_TESTS ON)
set(LIBWINDOWMAKERLOOK_BUILD_TESTS ON)
set(LIBFLUXBOXLOOK_BUILD_TESTS ON)
set(LIBENLIGHTENMENT16LOOK_BUILD_TESTS ON)
set(LIBMENTALOOK_BUILD_TESTS ON)

# --- NewGUI (external/NewGUI) ---------------------------------------------------
# "+" in front means checked out at another commit than this checkout records,
# "U" a merge conflict. A warning, not an error: during an update
# (cmake-canonical/docs/guide/submodules.md) that is intended.
find_package(Git QUIET)
if(Git_FOUND AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/.git)
  execute_process(COMMAND ${GIT_EXECUTABLE} submodule status --recursive
                  WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
                  OUTPUT_VARIABLE submodule_status ERROR_QUIET)
  if(submodule_status MATCHES "(^|\n)[+U]")
    message(WARNING "A submodule is not at the recorded commit:\n"
                    "${submodule_status}Unless you are updating it, run: "
                    "git submodule update --init --recursive")
  endif()
endif()
if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/external/NewGUI/libngui/CMakeLists.txt)
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/.git)
    message(FATAL_ERROR "Submodule external/NewGUI is missing. "
                        "Run: git submodule update --init --recursive")
  else()
    message(FATAL_ERROR "external/NewGUI is empty: this source tree is no git "
                        "checkout but an archive made without submodules. Use "
                        "a clone or a complete archive (cmake-canonical/docs/guide/submodules.md).")
  endif()
endif()
# Only NewGUI's package libngui, with what the tests need: the test kit and
# Skia, which renders the look.
block()
  if(BUILD_TESTING)
    set(LIBNGUI_BUILD_TESTKIT ON)
    set(LIBNGUI_WITH_SKIA ON)
  endif()
  set(CMAKE_COMPILE_WARNING_AS_ERROR OFF)
  set(CMAKE_C_CLANG_TIDY "")
  set(CMAKE_CXX_CLANG_TIDY "")
  string(APPEND CMAKE_C_FLAGS " -w")
  string(APPEND CMAKE_CXX_FLAGS " -w")
  add_subdirectory(external/NewGUI/libngui EXCLUDE_FROM_ALL SYSTEM)
endblock()

# --- Packages -------------------------------------------------------------------
add_subdirectory(libyarulook)
add_subdirectory(libadwaitalook)
add_subdirectory(libbreezelook)
add_subdirectory(libmintlook)
add_subdirectory(libelementarylook)
add_subdirectory(libcosmiclook)
add_subdirectory(libgreybirdlook)
add_subdirectory(libdeepinlook)
add_subdirectory(libukuilook)
add_subdirectory(libenlightenmentlook)
add_subdirectory(libarclook)
add_subdirectory(libmaterialook)
add_subdirectory(libnumixlook)
add_subdirectory(libambiancelook)
add_subdirectory(libclearlookslook)
add_subdirectory(liboxygenlook)
add_subdirectory(libmotiflook)
add_subdirectory(libnextsteplook)
add_subdirectory(libathenalook)
add_subdirectory(libfvwmlook)
add_subdirectory(libctwmlook)
add_subdirectory(libwindowsclassiclook)
add_subdirectory(libos2warplook)
add_subdirectory(libopenlooklook)
add_subdirectory(libriscoslook)
add_subdirectory(libworkbenchlook)
add_subdirectory(libgemlook)
add_subdirectory(libmetallook)
add_subdirectory(libfusionlook)
add_subdirectory(libplastiklook)
add_subdirectory(libkeramiklook)
add_subdirectory(libplan9look)
add_subdirectory(libbluecurvelook)
add_subdirectory(libserenityoslook)
add_subdirectory(libnimbuslook)
add_subdirectory(libindustriallook)
add_subdirectory(libxfcelook)
add_subdirectory(libraleighlook)
add_subdirectory(libqtcurvelook)
add_subdirectory(libkde2look)
add_subdirectory(libhumanlook)
add_subdirectory(libcruxlook)
add_subdirectory(libkde1look)
add_subdirectory(libmistlook)
add_subdirectory(libthinicelook)
add_subdirectory(libicewmlook)
add_subdirectory(libwindowmakerlook)
add_subdirectory(libfluxboxlook)
add_subdirectory(libenlightenment16look)
add_subdirectory(libmentalook)
