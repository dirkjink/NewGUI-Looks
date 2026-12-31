// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>

namespace raleighlook::details {

using lookcommon::hex;
using lookcommon::mix;
using lookcommon::shade;

/// \param color An opaque color.
/// \return Whether text on it has to be black.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color);

/// What is drawn on a surface: shades of its color (docs/looks/raleigh-look.md,
/// "Shades").
struct Surface {
  ngui::gfx::Color face{};   ///< Its own color.
  ngui::gfx::Color light{};  ///< The light edge.
  ngui::gfx::Color dark{};   ///< The dark one.
  ngui::gfx::Color mid{};    ///< Between the two.
};

/// \param face The color of a surface.
/// \return What it is drawn with.
[[nodiscard]] Surface surface_of(const ngui::gfx::Color& face);

/// What everything is drawn in: a few colors, and shades of them.
struct Theme {
  bool dark = false;               ///< Whether windows are dark.
  ngui::gfx::Color paper{};        ///< Windows and controls.
  ngui::gfx::Color ink{};          ///< Text, arrows and marks.
  ngui::gfx::Color hover{};        ///< What the mouse is over.
  ngui::gfx::Color pressed{};      ///< What is pressed, on, or another tab.
  ngui::gfx::Color field{};        ///< Text fields and lists.
  ngui::gfx::Color field_off{};    ///< The same when they are disabled.
  ngui::gfx::Color gray{};         ///< Disabled text.
  ngui::gfx::Color chosen{};       ///< The accent: what is chosen.
  ngui::gfx::Color chosen_text{};  ///< Text on it.
};

/// \param paper The color of windows, which tells the variant.
/// \param chosen The accent.
/// \return The colors to draw with.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper,
                               const ngui::gfx::Color& chosen);

}  // namespace raleighlook::details
