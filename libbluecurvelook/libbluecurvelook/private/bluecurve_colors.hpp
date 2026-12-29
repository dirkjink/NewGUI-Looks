// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace bluecurvelook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// Makes a color lighter or darker, and stronger or paler with it. Bluecurve's
/// lines and gradients are such tones of a few colors (docs/bluecurve-look.md,
/// "Tones").
/// \param color The color.
/// \param factor What its lightness and its saturation are multiplied by; both
/// end at 1.
/// \return The tone, as opaque as \a color.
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

/// What everything is drawn in: a few colors, and tones of the window's.
struct Theme {
  bool dark = false;               ///< Whether windows are dark.
  ngui::gfx::Color paper{};        ///< Windows and controls.
  ngui::gfx::Color ink{};          ///< Text.
  ngui::gfx::Color hover{};        ///< A button under the mouse.
  ngui::gfx::Color pressed{};      ///< One that is pressed, on, or another tab.
  ngui::gfx::Color off{};          ///< A disabled button.
  ngui::gfx::Color field{};        ///< Text fields, lists and check boxes.
  ngui::gfx::Color field_off{};    ///< A disabled text field.
  ngui::gfx::Color gray{};         ///< Disabled text.
  ngui::gfx::Color sign{};         ///< Arrows.
  ngui::gfx::Color light{};        ///< The light edge of what is raised.
  ngui::gfx::Color edge{};         ///< The dark edge of what is raised.
  ngui::gfx::Color line{};         ///< The line around buttons.
  ngui::gfx::Color soft{};         ///< That around fields and grooves, grips.
  ngui::gfx::Color trough{};       ///< Grooves, and etched lines.
  ngui::gfx::Color trough_edge{};  ///< The dark edge of a slider's groove.
  ngui::gfx::Color etched{};       ///< The light line beside an etched one.
  ngui::gfx::Color chosen{};       ///< The accent: what is chosen.
  ngui::gfx::Color chosen_text{};  ///< Text on it.
};

/// \param paper The color of windows, which tells the variant.
/// \param chosen The accent.
/// \return The colors to draw with.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper,
                               const ngui::gfx::Color& chosen);

/// The colors of a title bar.
struct Caption {
  ngui::gfx::Color bar{};      ///< The bar below the title.
  ngui::gfx::Color area{};     ///< What the buttons stand on.
  ngui::gfx::Color outline{};  ///< The line around a button.
  ngui::gfx::Color top{};      ///< The upper end of a button's surface.
  ngui::gfx::Color bottom{};   ///< Its lower end.
  ngui::gfx::Color light{};    ///< Its light edge.
  ngui::gfx::Color edge{};     ///< Its dark edge.
  ngui::gfx::Color sign{};     ///< Its sign.
};

/// \param theme The colors drawn with.
/// \param focus Whether the window has the focus.
/// \return The colors of its title bar.
[[nodiscard]] Caption caption_of(const Theme& theme, bool focus);

}  // namespace bluecurvelook::details
