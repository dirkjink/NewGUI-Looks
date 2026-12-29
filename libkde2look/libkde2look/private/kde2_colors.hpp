// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace kde2look::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// Makes a color lighter as Qt 2 does: every channel times a factor; what goes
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

/// What everything is drawn in: the color of windows and shades of it
/// (docs/kde2-look.md, "Shades"), fields, text and the accent.
struct Theme {
  bool dark = false;               ///< Whether windows are dark.
  ngui::gfx::Color paper{};        ///< Windows and controls.
  ngui::gfx::Color light{};        ///< The light edge, and check boxes.
  ngui::gfx::Color midlight{};     ///< Under the mouse, and where gradients
                                   ///< begin.
  ngui::gfx::Color low{};          ///< Where they end.
  ngui::gfx::Color mid{};          ///< The dark edge, and what is pressed.
  ngui::gfx::Color edge{};         ///< The line around everything.
  ngui::gfx::Color ink{};          ///< Text, arrows and marks.
  ngui::gfx::Color pale{};         ///< Disabled text.
  ngui::gfx::Color field{};        ///< Text fields and lists.
  ngui::gfx::Color chosen{};       ///< The accent: what is chosen.
  ngui::gfx::Color chosen_text{};  ///< Text on it.
};

/// \param paper The color of windows, which tells the variant.
/// \param chosen The accent.
/// \return The colors to draw with.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper,
                               const ngui::gfx::Color& chosen);

}  // namespace kde2look::details
