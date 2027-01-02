# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libjugendstillook/libjugendstillook/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libjugendstillook VERSION 0.1.0
  DESCRIPTION "Jugendstil, a floral Art Nouveau look for NewGUI"
  LANGUAGES CXX)

# Not in add_look_package(): it works only in the directory's own scope.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()

# How a look package is built and installed, its options and tests included, is
# the same for all looks (liblookcommon/cmake/liblookcommon-look-package.cmake).
if(NOT TARGET lookcommon::lookcommon)
  find_package(liblookcommon 0.1 CONFIG REQUIRED)
endif()

# Keep the plugin self-contained, including when built against an installed
# libngui. Only a change to the original font updates its generated header.
include(GNUInstallDirs)
function(jugendstil_embed_font family)
  string(TOLOWER "${family}" id)
  set(font "${CMAKE_CURRENT_SOURCE_DIR}/data/fonts/${family}-Regular.ttf")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${font}")
  file(SIZE "${font}" font_size)
  file(READ "${font}" bytes HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
  string(REPEAT "0x[0-9a-f][0-9a-f]," 24 line)
  string(REGEX REPLACE "(${line})" "\\1\n" bytes "${bytes}")
  file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/libjugendstillook/private/${id}_data.hpp"
    CONTENT [=[// Generated from @family@-Regular.ttf, Copyright (c) 2011 Cyreal, OFL-1.1.
#pragma once
#include <array>
namespace jugendstillook::details {
inline constexpr std::array<unsigned char, @font_size@> @id@_data = {
@bytes@
};
}
]=] @ONLY)
  install(FILES "data/fonts/${family}-OFL.txt"
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/libjugendstillook)
endfunction()

jugendstil_embed_font(Federant)
jugendstil_embed_font(Federo)

add_look_package(jugendstil
  SOURCES
    libjugendstillook/jugendstil_control_look.cpp
    libjugendstillook/jugendstil_control_look_containers.cpp
    libjugendstillook/jugendstil_control_look_lists.cpp
    libjugendstillook/jugendstil_drawing.cpp
    libjugendstillook/jugendstil_fonts.cpp
    libjugendstillook/jugendstil_ornaments.cpp
    libjugendstillook/jugendstil_palette.cpp
    libjugendstillook/jugendstil_poppies.cpp
    libjugendstillook/jugendstil_tree_art.cpp
    libjugendstillook/jugendstil_tree_drawing.cpp
    libjugendstillook/jugendstil_tree_scroll.cpp
    libjugendstillook/jugendstil_window_decorator.cpp
  PLUGIN_SOURCE libjugendstillook/jugendstil_look_plugin.cpp
  HEADERS
    libjugendstillook/jugendstil_look.hpp
    libjugendstillook/jugendstil_tree.hpp
  PRIVATE_HEADERS
    libjugendstillook/private/jugendstil_colors.hpp
    libjugendstillook/private/jugendstil_control_look.hpp
    libjugendstillook/private/jugendstil_drawing.hpp
    libjugendstillook/private/jugendstil_fonts.hpp
    libjugendstillook/private/jugendstil_klatschmohn.hpp
    libjugendstillook/private/jugendstil_tree_art.hpp
    libjugendstillook/private/jugendstil_tree_drawing.hpp
    libjugendstillook/private/jugendstil_window_decorator.hpp
  UNIT_TESTS
    libjugendstillook/jugendstil_colors.test.cpp
  FUZZ_TARGETS
    libjugendstillook/jugendstil_control_look.fuzz.cpp
    libjugendstillook/jugendstil_window_decorator.fuzz.cpp)

# These optional native widgets are linked by the application. The look
# plugin only needs the outline drawing hooks.
target_sources(libjugendstillook PRIVATE
  libjugendstillook/jugendstil_tree.cpp
  libjugendstillook/jugendstil_tree_frame.cpp)
