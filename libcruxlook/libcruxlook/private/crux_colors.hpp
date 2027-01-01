// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace cruxlook::details {

using lookcommon::hex;
using lookcommon::mix;

/// A step on the way from black over \a color to white: the theme makes all
/// colors of its accent so (docs/looks/crux-look.md, "Tones").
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
