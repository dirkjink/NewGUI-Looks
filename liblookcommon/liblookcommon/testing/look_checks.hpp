// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief What every look has to do, checked the same way for all of them. A
/// check adds a failure to the running test for everything that is wrong.

#include <libngui/error.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>

#include <cstdint>
#include <expected>
#include <filesystem>
#include <functional>
#include <string_view>
#include <vector>

namespace lookcommon::testing {

/// A look's function that adds it to a registry.
using RegisterLook =
    std::expected<void, ngui::Error>(ngui::look::LookRegistry& registry);

/// Checks that a look can be registered once, is refused with
/// ErrorCode::already_exists the second time, and is then found for a backend
/// with the core profile only, at conformance level C1.
/// \param register_look The look's function.
/// \param look_id The constant that applications find the look by.
/// \param id The id the look must have.
/// \param name The name the look must have.
void check_registration(RegisterLook* register_look, std::string_view look_id,
                        std::string_view id, std::string_view name);

/// Checks that a registry loads the plugin of a look, and that the look in it
/// has the name and version of the linked one.
/// \param plugin The plugin's file.
/// \param look_id The id it must register.
/// \param linked The look as the library makes it.
void check_plugin(const std::filesystem::path& plugin, std::string_view look_id,
                  const ngui::look::ControlLook& linked);

/// Checks that no drawing method the test kit lists makes the canvas discard an
/// operation, in any state, on an empty rectangle, one of a pixel, and ones
/// with NaN, infinite and swapped edges.
/// \param look The look.
/// \param palettes The colors to draw with, one after the other.
void check_odd_rectangles(const ngui::look::ControlLook& look,
                          const std::vector<ngui::look::Palette>& palettes);

/// Checks that a square flat button without a label, as in a tool bar, shows
/// its icon of 20 x 20 in the middle and the window at its edge.
/// \param look The look.
/// \param palette The colors.
/// \param window The window's color.
/// \param side The button's width and height.
void check_tool_button_icon(const ngui::look::ControlLook& look,
                            const ngui::look::Palette& palette,
                            const ngui::test::Rgba8& window, float side = 30);

/// Draws a check box or a radio button in a state, light or dark.
using DrawMark = std::function<ngui::test::Image(
    bool radio, ngui::look::ControlStateFlags flags, bool dark)>;

/// Checks that check boxes and radio buttons, on and off, light and dark, show
/// the focus: some of their pixels change clearly in green.
/// \param mark Draws one from the image's upper left corner on.
/// \param side The width and height of the part of the image to look at.
/// \param unmarked How many pixels may change without counting as a sign.
void check_focus_of_marks(const DrawMark& mark, std::int32_t side,
                          int unmarked = 5);

/// Checks that a spinner's button looks the same pressed as NewGUI's spinner
/// says it (activated) and as other controls do (clicked), other than at rest,
/// and that a disabled one does not show that it is pressed.
/// \param look The look.
/// \param palette The colors.
/// \param size The button's size.
/// \param pressed The color of the pressed button's middle.
/// \param tolerance How far each component of it may be off.
void check_pressed_spinner_button(const ngui::look::ControlLook& look,
                                  const ngui::look::Palette& palette,
                                  const ngui::gfx::Size& size,
                                  const ngui::test::Rgba8& pressed,
                                  int tolerance = 2);

/// How large controls are around a line of the plain font.
struct LineSizes {
  float button = 0;               ///< What a button adds to the line's height.
  float menu_field = 0;           ///< What a drop-down adds to it.
  float text_control = 0;         ///< The least that a text field adds to it.
  float mark = 0;                 ///< A check box, with a font of 12 pixels.
  ngui::gfx::Size switch_size{};  ///< A switch, with a font of 12 pixels.
  float inset = 0;                ///< The least inset above a field's text.
};

/// Checks the heights of a look whose controls follow the height of the font's
/// line, and that a text field has room for the text between its insets.
/// \param look The look.
/// \param sizes The sizes.
void check_line_sizes(const ngui::look::ControlLook& look,
                      const LineSizes& sizes);

/// How large controls are in pixels with a certain font.
struct FontSizes {
  float font = 12;                ///< The size of the font in pixels.
  float button = 0;               ///< The height of a button.
  float menu_field = 0;           ///< The height of a drop-down.
  float tab_bar = 0;              ///< The height of a row of tabs.
  float mark = 0;                 ///< The height of a check box.
  ngui::gfx::Size switch_size{};  ///< The size of a switch without its rim.
  float switch_rim = 0;           ///< What its rim adds, with any font.
  float inset = 0;                ///< The least inset above a field's text.
};

/// Checks the heights of a look whose controls grow with the size of the font:
/// each one is its size times the plain font's over \a sizes.font, rounded, and
/// a text field has room for the text between its insets.
/// \param look The look.
/// \param sizes The sizes.
void check_font_sizes(const ngui::look::ControlLook& look,
                      const FontSizes& sizes);

}  // namespace lookcommon::testing
