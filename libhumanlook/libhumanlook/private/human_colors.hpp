// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace humanlook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// Makes a color lighter or darker, and stronger or paler with it: nearly all
/// colors of the look are such tones of a few (docs/human-look.md, "Tones").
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

/// The factors of the lines.
namespace factor {
inline constexpr float button_line = 0.45F;  ///< Around buttons.
inline constexpr float line = 0.5F;          ///< Around fields, bars and tabs.
inline constexpr float list_line = 0.667F;   ///< Around lists.
inline constexpr float menu_line = 0.692F;   ///< Around menus.
inline constexpr float off_line = 0.7F;      ///< Around what is disabled.
inline constexpr float bar_line = 0.821F;    ///< Below a menu bar.
inline constexpr float accent_line = 0.65F;  ///< Around what has the accent.
inline constexpr float glow = 1.421F;        ///< The accent beside that line.
}  // namespace factor

/// What everything is drawn in: a few colors, and tones of them.
struct Theme {
  bool dark = false;               ///< Whether windows are dark.
  ngui::gfx::Color paper{};        ///< Windows and controls.
  ngui::gfx::Color ink{};          ///< Text and arrows.
  ngui::gfx::Color field{};        ///< Text fields.
  ngui::gfx::Color gray{};         ///< Disabled text.
  ngui::gfx::Color accent{};       ///< Marks, progress, focus, the mouse.
  ngui::gfx::Color chosen{};       ///< Chosen rows and items.
  ngui::gfx::Color chosen_text{};  ///< Text on them.
  ngui::gfx::Color title{};        ///< The title bar.
};

/// \param theme The colors drawn with.
/// \param strength How opaque the light is on light windows, 0 to 1.
/// \return The white of a light edge; on dark windows there is far less of it.
[[nodiscard]] ngui::gfx::Color gleam(const Theme& theme, float strength);

/// \param strength How opaque the shadow is, 0 to 1.
/// \return The black of a shadow.
[[nodiscard]] ngui::gfx::Color shadow(float strength);

/// \param paper The color of windows, which tells the variant.
/// \param accent The accent.
/// \param chosen The color of chosen rows.
/// \param title The color of the title bar.
/// \return The colors to draw with.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper,
                               const ngui::gfx::Color& accent,
                               const ngui::gfx::Color& chosen,
                               const ngui::gfx::Color& title);

}  // namespace humanlook::details
