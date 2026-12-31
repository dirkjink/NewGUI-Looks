# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# The build of a look package, the same for every look but for its names and
# files:
# - add_look_package(), called by the package's CMakeLists.txt after project();
# - add_look_tests(), called by the CMakeLists.txt of its functional tests.
#
# A package gets them with lookcommon::lookcommon, which it needs anyway: in
# the workspace from liblookcommon's CMakeLists.txt, on its own from the
# installed package (liblookcommon-config.cmake). So it still builds on its
# own, against the installation. That looks share CMake code deviates from the
# rules LAY-5, CMK-11 and CMK-16 of the template; see CONVENTION.md.
#
# No switches for what a single look does differently: such a look sets it on
# its targets after the call, as libathenalook does.

# add_look_package(<look>
#   SOURCES <file>...          compiled into the library and into the plugin
#   PLUGIN_SOURCE <file>       the plugin's entry, in the plugin only
#   HEADERS <file>...          public headers, installed
#   PRIVATE_HEADERS <file>...  internal headers, never installed
#   [PLUGIN_NAME <name>]       the plugin is ngui-look-<name>; <look> if left out
#   [LOOKS <look>...]          other looks whose libraries this one links
#   [UNIT_TESTS <file>...]     *.test.cpp
#   [FUZZ_TARGETS <file>...])  *.fuzz.cpp
#
# For the look "fluxbox" of the package libfluxboxlook it creates:
# - the library libfluxboxlook, fluxboxlook::fluxboxlook;
# - the plugin libfluxboxlook_plugin, fluxboxlook::plugin, unless
#   LIBFLUXBOXLOOK_BUILD_PLUGIN is off;
# - the unit tests and fuzz targets, each named after its source:
#   libfluxboxlook/fluxbox_colors.test.cpp -> libfluxboxlook.fluxbox_colors.test;
# - libfluxboxlook_api_docs with LIBFLUXBOXLOOK_BUILD_API_DOCS;
# - the installation, and the functional tests in tests/.
# Paths are relative to the package root.
#
# include(CTest) stays in the package's CMakeLists.txt (rule TEST-4): called in a
# function, it would switch testing on in the function's scope only, and ctest
# would find no test in a package built on its own.
function(add_look_package look)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "PLUGIN_SOURCE;PLUGIN_NAME"
    "SOURCES;HEADERS;PRIVATE_HEADERS;LOOKS;UNIT_TESTS;FUZZ_TARGETS")
  if(arg_UNPARSED_ARGUMENTS OR arg_KEYWORDS_MISSING_VALUES)
    message(FATAL_ERROR "add_look_package(${look}): unknown arguments \"${arg_UNPARSED_ARGUMENTS}\", "
                        "keywords without a value \"${arg_KEYWORDS_MISSING_VALUES}\"")
  endif()
  foreach(required IN ITEMS SOURCES PLUGIN_SOURCE HEADERS PRIVATE_HEADERS)
    if(NOT arg_${required})
      message(FATAL_ERROR "add_look_package(${look}): ${required} is missing")
    endif()
  endforeach()
  set(package lib${look}look)
  if(NOT PROJECT_NAME STREQUAL package)
    message(FATAL_ERROR "add_look_package(${look}) belongs in the project ${package}, not in ${PROJECT_NAME}")
  endif()
  set(namespace ${look}look)
  string(TOUPPER "${package}" macro)
  if(NOT arg_PLUGIN_NAME)
    set(arg_PLUGIN_NAME ${look})
  endif()

  # Tests are on by default only when the package is the top-level project.
  # A workspace (superbuild) switches them on explicitly; a third-party
  # consumer pulling the package in via add_subdirectory/FetchContent does not.
  option(${macro}_BUILD_TESTS "Build ${package} unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
  option(${macro}_BUILD_PLUGIN "Build the look plugin ngui-look-${arg_PLUGIN_NAME}" ON)
  option(${macro}_BUILD_API_DOCS "Add the target ${package}_api_docs (requires Doxygen)" OFF)
  option(${macro}_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
  if(${macro}_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "${macro}_FUZZING requires Clang (libFuzzer); use the preset fuzz with CC=clang CXX=clang++")
  endif()

  include(GenerateExportHeader)
  include(GNUInstallDirs)
  include(CMakePackageConfigHelpers)

  # --- Dependencies -------------------------------------------------------------
  # NewGUI's core: a look draws only through the canvas, palette and text system
  # it is handed, so it needs no backend and no platform. In the workspace the
  # target exists already; otherwise it comes from an installed NewGUI.
  if(NOT TARGET ngui::ngui)
    find_package(libngui 0.1 CONFIG REQUIRED)
  endif()
  set(libraries "")
  # The installed package finds them again: a static library needs them all for
  # linking.
  set(find_dependencies "find_dependency(libngui 0.1 CONFIG)\nfind_dependency(liblookcommon 0.1 CONFIG)")
  foreach(other IN LISTS arg_LOOKS)
    if(NOT TARGET ${other}look::${other}look)
      find_package(lib${other}look 0.1 CONFIG REQUIRED)
    endif()
    list(APPEND libraries ${other}look::${other}look)
    string(APPEND find_dependencies "\nfind_dependency(lib${other}look 0.1 CONFIG)")
  endforeach()
  # What all looks draw with; already found, since it brings this function.
  list(APPEND libraries lookcommon::lookcommon)

  # --- Version compatibility ----------------------------------------------------
  # Semantic versioning: a new major version may break the API and ABI, and so
  # may every new minor version while the major version is 0. The soname and
  # the installed package's compatibility follow that: libfluxboxlook.so.0.1 and
  # SameMinorVersion during 0.x, libfluxboxlook.so.1 and SameMajorVersion from
  # 1.0 on. A consumer built against 0.1 then neither loads nor finds 0.2
  # (CMK-8, CMK-14).
  if(PROJECT_VERSION_MAJOR EQUAL 0)
    set(soversion 0.${PROJECT_VERSION_MINOR})
    set(compatibility SameMinorVersion)
  else()
    set(soversion ${PROJECT_VERSION_MAJOR})
    set(compatibility SameMajorVersion)
  endif()

  # --- Library target -----------------------------------------------------------
  # Target name keeps the lib prefix (unique in a workspace), the file name and
  # the exported name drop it: libfluxboxlook.a / libfluxboxlook.so, imported as
  # fluxboxlook::fluxboxlook.
  add_library(${package})
  add_library(${namespace}::${namespace} ALIAS ${package})
  set_target_properties(${package} PROPERTIES
    OUTPUT_NAME               ${namespace}
    EXPORT_NAME               ${namespace}
    # Debug and Release installed into one prefix (multi-config) must not
    # overwrite each other: libfluxboxlookd.a next to libfluxboxlook.a.
    DEBUG_POSTFIX             d
    VERSION                   ${PROJECT_VERSION}
    SOVERSION                 ${soversion}
    CXX_VISIBILITY_PRESET     hidden
    VISIBILITY_INLINES_HIDDEN ON)

  # Generated headers live in the binary tree but keep the <libfluxboxlook/...>
  # prefix.
  generate_export_header(${package}
    BASE_NAME        ${package}
    EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/${package}/export.hpp)
  configure_file(${CMAKE_CURRENT_FUNCTION_LIST_DIR}/look-version.hpp.in
    ${PROJECT_BINARY_DIR}/${package}/version.hpp @ONLY)

  # All file sets are created here, with explicit base dirs.
  target_sources(${package}
    PRIVATE
      ${arg_SOURCES}
    # Public API. Base dir is the package root, so the include path is
    # <libfluxboxlook/...> in the build tree and after installation.
    PUBLIC FILE_SET HEADERS
      BASE_DIRS ${PROJECT_SOURCE_DIR}
      FILES ${arg_HEADERS}
    # Generated headers need their own file set: base dirs of one file set must
    # not nest, and the binary dir usually sits below the source dir.
    PUBLIC FILE_SET generated TYPE HEADERS
      BASE_DIRS ${PROJECT_BINARY_DIR}
      FILES
        ${PROJECT_BINARY_DIR}/${package}/export.hpp
        ${PROJECT_BINARY_DIR}/${package}/version.hpp
    # Internal headers: usable while building, never installed.
    PRIVATE FILE_SET private TYPE HEADERS
      BASE_DIRS ${PROJECT_SOURCE_DIR}
      FILES ${arg_PRIVATE_HEADERS})

  # NewGUI's headers use C++23, and the public header includes them.
  target_compile_features(${package} PUBLIC cxx_std_23)
  target_link_libraries(${package} PUBLIC ngui::ngui PRIVATE ${libraries})
  if(NOT BUILD_SHARED_LIBS)
    target_compile_definitions(${package} PUBLIC ${macro}_STATIC_DEFINE)
  endif()
  set(installed_targets ${package})

  # --- Look plugin --------------------------------------------------------------
  # The same look for LookRegistry::load_plugin() and load_plugins():
  # ngui-look-fluxbox.so. It compiles the look's sources itself, since a shared
  # libfluxboxlook exports only the public API, and exports only the plugin's
  # functions, with an export macro of its own.
  if(${macro}_BUILD_PLUGIN)
    add_library(${package}_plugin MODULE ${arg_PLUGIN_SOURCE} ${arg_SOURCES})
    add_library(${namespace}::plugin ALIAS ${package}_plugin)
    generate_export_header(${package}_plugin
      BASE_NAME        ${package}_plugin
      EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/${package}/private/plugin_export.hpp)
    set_target_properties(${package}_plugin PROPERTIES
      OUTPUT_NAME               ngui-look-${arg_PLUGIN_NAME}
      EXPORT_NAME               plugin
      PREFIX                    ""
      CXX_VISIBILITY_PRESET     hidden
      VISIBILITY_INLINES_HIDDEN ON)
    target_include_directories(${package}_plugin PRIVATE ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
    target_compile_definitions(${package}_plugin PRIVATE ${macro}_STATIC_DEFINE)
    target_compile_features(${package}_plugin PRIVATE cxx_std_23)
    target_link_libraries(${package}_plugin PRIVATE ngui::ngui ${libraries})
    list(APPEND installed_targets ${package}_plugin)
  endif()

  # The shared libraries of other looks lie beside the library and the plugin
  # once installed.
  if(arg_LOOKS)
    if(APPLE)
      set(rpath "@loader_path")
    else()
      set(rpath "$ORIGIN")
    endif()
    set_target_properties(${installed_targets} PROPERTIES INSTALL_RPATH "${rpath}")
  endif()

  # --- Unit tests and fuzz targets ------------------------------------------------
  # Unit tests (*.test.cpp next to the code) exercise internals. With hidden
  # visibility those symbols are not exported from a shared library, so unit
  # tests run in static configurations only; functional tests run in both.
  get_target_property(type ${package} TYPE)
  if(BUILD_TESTING AND ${macro}_BUILD_TESTS AND type STREQUAL "STATIC_LIBRARY")
    set(unit_tests ON)
  else()
    set(unit_tests OFF)
  endif()
  if((unit_tests OR ${macro}_FUZZING) AND NOT TARGET lookcommon::testing)
    message(FATAL_ERROR "The tests of ${package} need a liblookcommon built with "
                        "LIBLOOKCOMMON_BUILD_TEST_LIBRARIES; without them set ${macro}_BUILD_TESTS=OFF")
  endif()
  if(unit_tests)
    foreach(source IN LISTS arg_UNIT_TESTS)
      _look_target_name(${source} name)
      add_executable(${name} ${source})
      target_link_libraries(${name} PRIVATE ${package} lookcommon::lookcommon)
      add_test(NAME ${name} COMMAND ${name})
    endforeach()
  endif()

  # A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
  # libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
  # of the code under test (cmake-canonical/docs/spec/testing.md, TEST-8). It is
  # built one of two ways:
  # - regression, in every test run and with any compiler: linked with
  #   lookcommon::fuzz_main, it replays the empty input and its corpus
  #   fuzz/corpus/<target>/ (static configurations only, as unit tests);
  # - with LIBFLUXBOXLOOK_FUZZING (Clang, preset "fuzz"): a libFuzzer
  #   executable, run by the nightly Fuzz workflow.
  foreach(source IN LISTS arg_FUZZ_TARGETS)
    _look_target_name(${source} name)
    if(${macro}_FUZZING)
      add_executable(${name} ${source})
      target_link_libraries(${name} PRIVATE ${package} lookcommon::testing)
      target_link_options(${name} PRIVATE -fsanitize=fuzzer)
    elseif(unit_tests)
      add_executable(${name} ${source})
      target_link_libraries(${name} PRIVATE ${package} lookcommon::testing lookcommon::fuzz_main)
      add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
    endif()
  endforeach()

  # --- API reference --------------------------------------------------------------
  if(${macro}_BUILD_API_DOCS)
    _look_api_docs(${look})
  endif()

  # --- Installation and package export --------------------------------------------
  # The plugin goes next to the library: loaded, not linked, its target only
  # names the file.
  set(config_dir ${CMAKE_INSTALL_LIBDIR}/cmake/${package})
  install(TARGETS ${installed_targets} EXPORT ${package}-targets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    FILE_SET HEADERS
    FILE_SET generated)
  install(EXPORT ${package}-targets NAMESPACE ${namespace}:: DESTINATION ${config_dir})
  configure_package_config_file(${CMAKE_CURRENT_FUNCTION_LIST_DIR}/look-config.cmake.in
    ${PROJECT_BINARY_DIR}/${package}-config.cmake
    INSTALL_DESTINATION ${config_dir})
  write_basic_package_version_file(${PROJECT_BINARY_DIR}/${package}-config-version.cmake
    COMPATIBILITY ${compatibility})
  install(FILES
      ${PROJECT_BINARY_DIR}/${package}-config.cmake
      ${PROJECT_BINARY_DIR}/${package}-config-version.cmake
    DESTINATION ${config_dir})
  install(FILES LICENSE
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${package})

  # --- Functional tests -----------------------------------------------------------
  if(BUILD_TESTING AND ${macro}_BUILD_TESTS)
    if(NOT unit_tests)
      message(STATUS "${package}: shared build, unit tests skipped (functional tests still run)")
    endif()
    add_subdirectory(tests)
  endif()
endfunction()

# add_look_tests(<look> <group>...): the functional tests of a look package, one
# program libfluxboxlook-tests.<group> for each <group>/driver.cpp: GoogleTest
# with NewGUI's test kit; Skia renders the look, as in an application.
#
# They build in the tree or on their own against an installed package; the
# caller finds it. The group "plugin" loads the look's plugin and is left out
# where that was not built.
function(add_look_tests look)
  set(package lib${look}look)
  set(namespace ${look}look)
  string(TOUPPER "${package}" macro)

  find_package(GTest CONFIG REQUIRED)
  include(GoogleTest)

  foreach(group IN LISTS ARGN)
    if(group STREQUAL "plugin" AND NOT TARGET ${namespace}::plugin)
      message(STATUS "${package}: built without its plugin, the plugin's tests are left out")
      continue()
    endif()
    set(name ${package}-tests.${group})
    add_executable(${name} ${group}/driver.cpp)
    target_link_libraries(${name} PRIVATE
      ${namespace}::${namespace} lookcommon::test_helpers ngui::testkit_main)
    # The build runs each program to list its tests. The default limit of 5 s is
    # too short for the sanitizers on a busy CI runner.
    gtest_discover_tests(${name} TEST_PREFIX ${name}.
      DISCOVERY_TIMEOUT 60 PROPERTIES TIMEOUT 120)
    if(group STREQUAL "plugin")
      target_compile_definitions(${name} PRIVATE
        ${macro}_TEST_PLUGIN="$<TARGET_FILE:${namespace}::plugin>")
      # Loaded, not linked: in the tree it must be built before the tests run.
      if(TARGET ${package}_plugin)
        add_dependencies(${name} ${package}_plugin)
      endif()
    endif()
  endforeach()
endfunction()

# The target of a unit test or fuzz target, from its path in the package.
function(_look_target_name source out)
  string(REGEX REPLACE "\\.cpp$" "" name "${source}")
  string(REPLACE "/" "." name "${name}")
  set(${out} ${name} PARENT_SCOPE)
endfunction()

# The API reference of a look package with Doxygen: the target
# libfluxboxlook_api_docs writes HTML to <build>/api/html. Input are the public
# headers, the generated ones in the build directory included (version.hpp), and
# the main page in docs/libfluxboxlook.dox. Every Doxygen warning fails the
# target, an undocumented element of the public API included, so the reference
# stays complete (rule CODE-36).
function(_look_api_docs look)
  set(package lib${look}look)
  string(TOUPPER "${package}" macro)
  find_package(Doxygen 1.9.8 REQUIRED)

  set(DOXYGEN_PROJECT_NAME "${package}")
  set(DOXYGEN_PROJECT_NUMBER "${PROJECT_VERSION}")
  set(DOXYGEN_PROJECT_BRIEF "${PROJECT_DESCRIPTION}")
  set(DOXYGEN_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/api")
  set(DOXYGEN_GENERATE_LATEX NO)
  # Include paths as a consumer writes them: <libfluxboxlook/fluxbox_look.hpp>.
  set(DOXYGEN_FULL_PATH_NAMES YES)
  set(DOXYGEN_STRIP_FROM_PATH "${PROJECT_SOURCE_DIR}" "${PROJECT_BINARY_DIR}")
  set(DOXYGEN_STRIP_FROM_INC_PATH ${DOXYGEN_STRIP_FROM_PATH})
  set(DOXYGEN_RECURSIVE YES)
  set(DOXYGEN_FILE_PATTERNS "*.hpp" "*.dox")
  # Not part of the supported API: the internal headers (never installed) and
  # the public-facing implementation details (installed, but not supported).
  set(DOXYGEN_EXCLUDE "${PROJECT_SOURCE_DIR}/${package}/private")
  set(DOXYGEN_EXCLUDE_SYMBOLS "${look}look::details" "details")
  set(DOXYGEN_EXTRACT_ALL NO)
  set(DOXYGEN_WARN_IF_UNDOCUMENTED YES)
  # A documented function without \param for each parameter, or without
  # \return for its value, is incomplete as well (rule CODE-36).
  set(DOXYGEN_WARN_NO_PARAMDOC YES)
  set(DOXYGEN_WARN_AS_ERROR FAIL_ON_WARNINGS)
  set(DOXYGEN_QUIET YES)
  # The export macro is noise in a signature: expanded to nothing.
  set(DOXYGEN_ENABLE_PREPROCESSING YES)
  set(DOXYGEN_MACRO_EXPANSION YES)
  set(DOXYGEN_EXPAND_ONLY_PREDEF YES)
  set(DOXYGEN_PREDEFINED "${macro}_EXPORT=")
  # Reproducible output: no generation date in the page footers, and no
  # graphs, which would depend on whether Graphviz happens to be installed.
  set(DOXYGEN_TIMESTAMP NO)
  set(DOXYGEN_HAVE_DOT NO)

  # The source directory is searched for *.hpp only: the sources and unit
  # tests sit next to the headers (P1204R0). Of the generated headers only
  # version.hpp is documented; export.hpp is written by CMake
  # (GenerateExportHeader) and holds no API of its own.
  doxygen_add_docs(${package}_api_docs
      "${PROJECT_SOURCE_DIR}/docs/${package}.dox"
      "${PROJECT_SOURCE_DIR}/${package}"
      "${PROJECT_BINARY_DIR}/${package}/version.hpp"
      COMMENT "Generating the ${package} API reference with Doxygen")
endfunction()
