// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace windowsclassiclook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// The color of the active window's title bar and of what is selected unless
/// the system has an accent color: the navy of the scheme "Windows Standard".
inline constexpr ngui::gfx::Color own_accent = hex(0x0A246A);
/// The title bar of the other windows, at the left.
inline constexpr ngui::gfx::Color inactive_caption = hex(0x808080);

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// The colors of a surface, its edges and what is disabled on it.
struct Shades {
  ngui::gfx::Color surface{};   ///< The surface.
  ngui::gfx::Color light{};     ///< Where light falls on its edges.
  ngui::gfx::Color dark{};      ///< The edges in the shade.
  ngui::gfx::Color darkest{};   ///< The outer edges in the shade.
  ngui::gfx::Color groove{};    ///< Scroll bars, and buttons that are on.
  ngui::gfx::Color disabled{};  ///< Signs and text that are disabled.
  /// What disabled signs and text are embossed with, a pixel to the lower
  /// right.
  ngui::gfx::Color emboss{};
};

/// \param color An opaque color.
/// \return The shades of a surface of that color.
[[nodiscard]] Shades shades_of(const ngui::gfx::Color& color);

/// \param color The color of a title bar at its left.
/// \return Its color at the right.
[[nodiscard]] ngui::gfx::Color caption_end(const ngui::gfx::Color& color);

/// \param color An opaque color.
/// \return The color of text on it: black or white.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace windowsclassiclook::details
