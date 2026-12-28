// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace fusionlook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// \param color An opaque color.
/// \param factor How much brighter, or below 1 darker, each channel gets.
/// \return The color, whose channels end at 1.
[[nodiscard]] ngui::gfx::Color times(const ngui::gfx::Color& color,
                                     float factor);

/// The few colors everything is drawn in; the others follow from them.
struct Theme {
  ngui::gfx::Color panel{};   ///< Windows.
  ngui::gfx::Color text{};    ///< Text and signs.
  ngui::gfx::Color base{};    ///< Lists, text fields and check boxes.
  ngui::gfx::Color page{};    ///< The chosen tab and its page.
  ngui::gfx::Color start{};   ///< Where the surface of a button begins.
  ngui::gfx::Color end{};     ///< Where it ends.
  ngui::gfx::Color line{};    ///< The lines around controls.
  ngui::gfx::Color accent{};  ///< What is chosen.
  ngui::gfx::Color focus{};   ///< The line around what is chosen or focused.
};

/// The colors of a surface at its two ends.
struct Face {
  ngui::gfx::Color start{};  ///< Above, or at the left.
  ngui::gfx::Color end{};    ///< Below, or at the right.
};

/// \param theme The colors drawn with.
/// \return The surface of a button.
[[nodiscard]] Face button_face(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The surface of a button under the mouse, and of a slider's thumb.
[[nodiscard]] Face light_face(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The surface of the default button, with a little of the accent.
[[nodiscard]] Face default_face(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The surface of a scroll bar's thumb and buttons.
[[nodiscard]] Face bar_face(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The color of what is pressed or on.
[[nodiscard]] ngui::gfx::Color pressed_color(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The color of disabled text.
[[nodiscard]] ngui::gfx::Color disabled_color(const Theme& theme);

/// \param theme The colors drawn with.
/// \param color What is filled.
/// \return The line around it: a darker one, in dark windows that of all
/// controls.
[[nodiscard]] ngui::gfx::Color done_line(const Theme& theme,
                                         const ngui::gfx::Color& color);

/// \param theme The colors drawn with.
/// \param part How much of the line's color is seen, 0 to 1.
/// \return A lighter line, on a window.
[[nodiscard]] ngui::gfx::Color faint_line(const Theme& theme, float part);

/// \param color An opaque color.
/// \return The color of text on it: white on the accent of Fusion and what is
/// as dark, or black.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace fusionlook::details
