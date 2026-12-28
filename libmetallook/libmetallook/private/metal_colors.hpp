// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace metallook::details {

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

/// The few colors everything is drawn in. A theme of Metal names six and black
/// and white; the others follow from them.
struct Theme {
  ngui::gfx::Color panel{};   ///< Windows and controls.
  ngui::gfx::Color text{};    ///< Text and signs.
  ngui::gfx::Color light{};   ///< Light lines, and the light in a surface.
  ngui::gfx::Color shade{};   ///< Where a surface ends, what is pressed or on.
  ngui::gfx::Color line{};    ///< The lines around controls.
  ngui::gfx::Color strong{};  ///< The chosen item of a menu, the focus.
  ngui::gfx::Color frame{};   ///< Thumbs, tabs and windows.
};

/// \param theme The colors drawn with.
/// \return The color of disabled text, signs and buttons.
[[nodiscard]] ngui::gfx::Color disabled_color(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The color a surface begins with.
[[nodiscard]] ngui::gfx::Color face_start(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The color of the chosen tab and of the edge of its page, a little
/// lighter than what is pressed.
[[nodiscard]] ngui::gfx::Color page_color(const Theme& theme);

/// \param color An opaque color.
/// \return The color of text on it: Metal's black, or white.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace metallook::details
