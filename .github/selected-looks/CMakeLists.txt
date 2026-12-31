# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# An application that links two looks from an installation; built and run by
# .github/scripts/selected-looks.sh.
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir>.")
endif()
project(selected-looks VERSION 0.1.0 LANGUAGES CXX)

find_package(libfluxboxlook 0.1 CONFIG REQUIRED)
find_package(libctwmlook 0.1 CONFIG REQUIRED)

add_executable(selected-looks main.cpp)
target_link_libraries(selected-looks PRIVATE fluxboxlook::fluxboxlook ctwmlook::ctwmlook)
