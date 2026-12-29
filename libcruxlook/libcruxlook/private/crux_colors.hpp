// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace cruxlook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// \param from A color.
/// \param to Another one.
/// \param part How much of \a to there is, 0 to 1.
/// \return The mixture, as opaque as \a from.
[[nodiscard]] ngui::gfx::Color mix(const ngui::gfx::Color& from,
                                   const ngui::gfx::Color& to, float part);

/// A step on the way from black over \a color to white: the theme makes all
/// colors of its accent so (docs/crux-look.md, "Tones").
/// \param color The color.
/// \param step 0 for black, 1 for \a color, 2 for white.
/// \return The tone, as opaque as \a color.
[[nodiscard]] ngui::gfx::Color tone(const ngui::gfx::Color& color, float step);

/// \param color An opaque color.
/// \return Whether text on it has to be black.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color);

/// What everything is drawn in: a few colors, and tones of them.
struct Theme {
  bool dark = false;          ///< Whether windows are dark.
  ngui::gfx::Color paper{};   ///< Windows and controls.
  ngui::gfx::Color ink{};     ///< Text and arrows.
  ngui::gfx::Color field{};   ///< Text fields.
  ngui::gfx::Color gray{};    ///< Disabled text.
  ngui::gfx::Color accent{};  ///< Title bars, thumbs, progress, focus.
};

/// The gray of windows the grays of the look were measured with.
inline constexpr std::uint8_t measured_paper = 0xDD;

/// A gray of the theme's metal. On windows of another color it is the same tone
/// of that color; on dark ones what is lighter than the window is far less so.
/// \param theme The colors drawn with.
/// \param measured The gray on windows of #measured_paper.
/// \return The color.
[[nodiscard]] ngui::gfx::Color metal(const Theme& theme, std::uint8_t measured);

/// \param strength How opaque the shadow is, 0 to 1.
/// \return The black of a shadow.
[[nodiscard]] ngui::gfx::Color shadow(float strength);

/// \param paper The color of windows, which tells the variant.
/// \param accent The accent.
/// \return The colors to draw with.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper,
                               const ngui::gfx::Color& accent);

}  // namespace cruxlook::details
