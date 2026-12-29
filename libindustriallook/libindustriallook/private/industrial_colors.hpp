// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace industriallook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// Makes a color lighter or darker, and stronger or paler with it: the colors
/// of the window frame are such tones of the accent.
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

/// The color of what is drawn on a surface: its own with some black in it, or
/// with some white if it is dark. All lines, edges and grips of the controls
/// are such tones (docs/industrial-look.md, "Tones").
/// \param surface The color of the surface.
/// \param part How much black or white there is, 0 to 1.
/// \return The tone, as opaque as \a surface.
[[nodiscard]] ngui::gfx::Color tone(const ngui::gfx::Color& surface,
                                    float part);

/// How much black or white there is in what is drawn on a surface.
namespace part {
inline constexpr float line = 0.374F;       ///< Around buttons and fields.
inline constexpr float hover_line = 0.33F;  ///< Around what the mouse is over.
inline constexpr float off_line = 0.171F;   ///< Around what is disabled.
inline constexpr float bar_line = 0.297F;   ///< Around parts of a scroll bar.
inline constexpr float rail_line = 0.211F;  ///< Around grooves and menus.
inline constexpr float rail = 0.142F;       ///< The groove itself.
inline constexpr float lane_line = 0.167F;  ///< Beside a scroll bar's groove.
inline constexpr float lane = 0.11F;        ///< That groove itself.
inline constexpr float dot = 0.138F;        ///< Around the dots of a grip.
inline constexpr float hover_dot = 0.118F;  ///< Those under the mouse.
inline constexpr float faint = 0.073F;      ///< Around a menu bar.
}  // namespace part

/// What everything is drawn in: a few colors, and tones of them.
struct Theme {
  bool dark = false;               ///< Whether windows are dark.
  ngui::gfx::Color paper{};        ///< Windows and controls.
  ngui::gfx::Color ink{};          ///< Text, arrows and marks.
  ngui::gfx::Color hover{};        ///< What the mouse is over; progress.
  ngui::gfx::Color pressed{};      ///< What is pressed, on, or another tab.
  ngui::gfx::Color off{};          ///< A disabled button.
  ngui::gfx::Color field{};        ///< Text fields and lists.
  ngui::gfx::Color field_off{};    ///< A disabled text field.
  ngui::gfx::Color gray{};         ///< Disabled text.
  ngui::gfx::Color chosen{};       ///< The accent: what is chosen.
  ngui::gfx::Color chosen_text{};  ///< Text on it.
};

/// \param paper The color of windows, which tells the variant.
/// \param chosen The accent.
/// \return The colors to draw with.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper,
                               const ngui::gfx::Color& chosen);

/// The colors of a window frame.
struct Caption {
  ngui::gfx::Color top{};        ///< The upper end of the title bar.
  ngui::gfx::Color bottom{};     ///< Its lower end.
  ngui::gfx::Color light{};      ///< The light edge above and at the left.
  ngui::gfx::Color dark{};       ///< The dark one below and at the right.
  ngui::gfx::Color side_top{};   ///< The border beside the title bar.
  ngui::gfx::Color side{};       ///< The border further below.
  ngui::gfx::Color rim{};        ///< The line around a button, translucent.
  ngui::gfx::Color face{};       ///< A button, translucent.
  ngui::gfx::Color hover{};      ///< One under the mouse, translucent.
  ngui::gfx::Color held{};       ///< One that is pressed, translucent.
  ngui::gfx::Color sign{};       ///< The sign of a button.
  ngui::gfx::Color held_sign{};  ///< That of one that is pressed.
};

/// \param theme The colors drawn with.
/// \param focus Whether the window has the focus.
/// \return The colors of its frame.
[[nodiscard]] Caption caption_of(const Theme& theme, bool focus);

}  // namespace industriallook::details
