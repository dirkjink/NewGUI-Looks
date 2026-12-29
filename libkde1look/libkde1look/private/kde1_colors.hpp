// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace kde1look::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// Makes a color lighter as Qt 1 does: every channel times a factor; what goes
/// beyond white makes it paler instead. The brightness is a whole number of
/// 255, rounded down as there.
/// \param color The color.
/// \param factor The factor, at least 0.
/// \return The lighter color, as opaque as \a color.
[[nodiscard]] ngui::gfx::Color lighter(const ngui::gfx::Color& color,
                                       float factor);

/// \param color A color.
/// \param divisor What its channels are divided by; above 0.
/// \return The darker color, as opaque as \a color.
[[nodiscard]] ngui::gfx::Color darker(const ngui::gfx::Color& color,
                                      float divisor);

/// \param from A color.
/// \param to Another one.
/// \param part How much of \a to there is, 0 to 1.
/// \return The mixture, as opaque as \a from.
[[nodiscard]] ngui::gfx::Color mix(const ngui::gfx::Color& from,
                                   const ngui::gfx::Color& to, float part);

/// \param color An opaque color.
/// \return Whether text on it has to be black.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color);

/// \param color An opaque color.
/// \return The color of text on it: black or white.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

/// The colors of a surface, its edges and what is disabled on it
/// (docs/kde1-look.md, "Shades").
struct Shades {
  ngui::gfx::Color surface{};   ///< The surface.
  ngui::gfx::Color light{};     ///< Where light falls on its edges.
  ngui::gfx::Color midlight{};  ///< The weaker light beside it.
  ngui::gfx::Color shade{};     ///< The edges in the shade.
  ngui::gfx::Color line{};      ///< The outer edges in the shade: black.
  ngui::gfx::Color groove{};    ///< Scroll bars, and buttons that are on.
  ngui::gfx::Color disabled{};  ///< Signs and text that are disabled.
  /// What disabled signs and text are embossed with, a pixel to the lower
  /// right.
  ngui::gfx::Color emboss{};
};

/// \param color An opaque color.
/// \return The shades of a surface of that color.
[[nodiscard]] Shades shades_of(const ngui::gfx::Color& color);

}  // namespace kde1look::details
