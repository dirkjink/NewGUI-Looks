# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# The program that shows Deepin's controls, built inside the image (Dockerfile):
# it needs the headers of Deepin's toolkit.
cmake_minimum_required(VERSION 3.28)
project(deepin-measure LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_AUTOMOC OFF)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Dtk6 REQUIRED COMPONENTS Core Gui Widget)
add_executable(deepin-measure main.cpp)
target_link_libraries(deepin-measure PRIVATE Qt6::Widgets Dtk6::Core Dtk6::Gui Dtk6::Widget)
install(TARGETS deepin-measure)
