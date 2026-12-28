// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace nextsteplook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// The color of the active window's title bar unless the system has an accent
/// color: NeXTSTEP's black.
inline constexpr ngui::gfx::Color own_accent = hex(0x000000);

/// NeXTSTEP's four grays: what light falls on, surfaces, shade and outlines.
/// Pressed surfaces and selected rows are white too.
inline constexpr ngui::gfx::Color white = hex(0xFFFFFF);
inline constexpr ngui::gfx::Color light_gray = hex(0xAAAAAA);
inline constexpr ngui::gfx::Color dark_gray = hex(0x555555);
inline constexpr ngui::gfx::Color black = hex(0x000000);
/// The grooves of sliders and scroll bars, between the two grays.
inline constexpr ngui::gfx::Color groove_gray = hex(0x808080);

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// The colors of a surface and its edges.
struct Shades {
  ngui::gfx::Color surface{};  ///< The surface.
  ngui::gfx::Color light{};    ///< Where light falls on its edges.
  ngui::gfx::Color dark{};     ///< The edges in the shade.
};

/// \param color An opaque color.
/// \return The shades a surface of that color has: those of the light gray and
/// of the black title bar as measured, others between them.
[[nodiscard]] Shades shades_of(const ngui::gfx::Color& color);

/// \param accent An opaque color.
/// \return The filled part of bars in that accent: the dark gray for black.
[[nodiscard]] ngui::gfx::Color bar_color_of(const ngui::gfx::Color& accent);

/// \param color An opaque color.
/// \return The color of text on it: black or white.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace nextsteplook::details
