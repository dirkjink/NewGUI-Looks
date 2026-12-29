// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace windowmakerlook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// Makes a color lighter or darker: the edges of a title bar are such shades.
/// \param color The color.
/// \param amount What is added to each of its channels, which end at 0 and 1.
/// \return The shade, as opaque as \a color.
[[nodiscard]] ngui::gfx::Color shift(const ngui::gfx::Color& color,
                                     float amount);

/// \param color The color.
/// \param factor What its channels are multiplied by; they end at 1.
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

/// What everything is drawn in (docs/windowmaker-look.md, "Colors").
struct Theme {
  bool dark = false;               ///< Whether windows are dark.
  ngui::gfx::Color paper{};        ///< Windows and controls.
  ngui::gfx::Color light{};        ///< The light edge of a box.
  ngui::gfx::Color shadow{};       ///< The dark one inside the black one.
  ngui::gfx::Color ink{};          ///< Text, arrows and marks.
  ngui::gfx::Color field{};        ///< Text fields.
  ngui::gfx::Color gray{};         ///< Disabled text.
  ngui::gfx::Color groove{};       ///< Behind handles and in empty bars.
  ngui::gfx::Color tab{};          ///< Tabs that are not chosen.
  ngui::gfx::Color tab_light{};    ///< Their light edge.
  ngui::gfx::Color chosen{};       ///< What is chosen, on or pressed.
  ngui::gfx::Color chosen_text{};  ///< Text on it.
};

/// \param paper The color of windows, which tells the variant.
/// \return The colors to draw with.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper);

}  // namespace windowmakerlook::details
