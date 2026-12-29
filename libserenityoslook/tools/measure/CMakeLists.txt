# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# The program that shows the controls, as a part of SerenityOS's own build
serenity_component(
    Controls
    RECOMMENDED
    TARGETS Controls
)
set(SOURCES controls.cpp)
serenity_app(Controls ICON app-widget-gallery)
target_link_libraries(Controls PRIVATE LibCore LibGfx LibGUI LibMain)
