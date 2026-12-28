# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# The program of the container (Dockerfile), not a part of the library
cmake_minimum_required(VERSION 3.28)
project(ukui-measure LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
add_executable(ukui-measure main.cpp)
target_link_libraries(ukui-measure PRIVATE Qt6::Widgets)
install(TARGETS ukui-measure)
