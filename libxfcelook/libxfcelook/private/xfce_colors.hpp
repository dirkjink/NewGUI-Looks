// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace xfcelook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// Makes a color lighter or darker, and stronger or paler with it: all lines
/// and edges are such shades of the surface they are on.
/// \param color The color.
/// \param factor What its lightness and its saturation are multiplied by; both
/// end at 1.
/// \return The shade, as opaque as \a color.
[[nodiscard]] ngui::gfx::Color shade(const ngui::gfx::Color& color,
                                     float factor);

/// \param from A color.
/// \param to Another one.
/// \param part How much of \a to there is, 0 to 1.
/// \return The mixture, as opaque as \a from.
[[nodiscard]] ngui::gfx::Color mix(const ngui::gfx::Color& from,
                                   const ngui::gfx::Color& to, float part);

/// \param color An opaque color.
/// \return Whether text on it has to be black.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color);

/// What is drawn on a surface: shades of its color (docs/xfce-look.md,
/// "Shades").
struct Surface {
  ngui::gfx::Color face{};   ///< Its own color, for what is flat.
  ngui::gfx::Color light{};  ///< The light edge.
  ngui::gfx::Color dark{};   ///< The line around it.
  ngui::gfx::Color mid{};    ///< The other edge, between the two.
  ngui::gfx::Color from{};   ///< Where the gradient begins, darker.
  ngui::gfx::Color to{};     ///< Where it ends, much lighter.
};

/// \param face The color of a surface.
/// \return What it is drawn with.
[[nodiscard]] Surface surface_of(const ngui::gfx::Color& face);

/// What everything is drawn in: a few colors, and shades of them.
struct Theme {
  bool dark = false;               ///< Whether windows are dark.
  ngui::gfx::Color paper{};        ///< Windows and controls.
  ngui::gfx::Color ink{};          ///< Text, arrows and marks.
  ngui::gfx::Color pressed{};      ///< What is pressed, on, or another tab.
  ngui::gfx::Color field{};        ///< Text fields and lists.
  ngui::gfx::Color gray{};         ///< Disabled text.
  ngui::gfx::Color chosen{};       ///< The accent: chosen or under the mouse.
  ngui::gfx::Color chosen_text{};  ///< Text on it.
};

/// \param paper The color of windows, which tells the variant.
/// \param chosen The accent.
/// \return The colors to draw with.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper,
                               const ngui::gfx::Color& chosen);

}  // namespace xfcelook::details
