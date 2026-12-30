// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace aftersteplook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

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

/// The colors of windows and controls (docs/afterstep-look.md, "Colors").
struct Theme {
  bool dark = false;         ///< Whether windows are dark.
  ngui::gfx::Color paper{};  ///< Windows.
  ngui::gfx::Color ink{};    ///< Text and signs on them.
  ngui::gfx::Color field{};  ///< Text fields and lists.
  ngui::gfx::Color gray{};   ///< Disabled text on windows.
  ngui::gfx::Color rule{};   ///< Around groups, and between controls.
};

/// AfterStep's blue, that of menus and buttons; also in dark colors.
inline constexpr ngui::gfx::Color blue = hex(0x586C7F);
/// AfterStep's violet, that of windows without the focus.
inline constexpr ngui::gfx::Color violet = hex(0x5C5B66);
/// AfterStep's brown, that of what is active.
inline constexpr ngui::gfx::Color brown = hex(0x665646);
/// Text on the blue and the violet.
inline constexpr ngui::gfx::Color bright = hex(0xE6E6E6);
/// Disabled text on the blue.
inline constexpr ngui::gfx::Color faint = hex(0x262D33);
/// Behind the handle of a scroll bar.
inline constexpr ngui::gfx::Color slot = hex(0x2E2D33);
/// The line around everything.
inline constexpr ngui::gfx::Color line = hex(0x000000);

/// \param paper The color of windows.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper);

/// \param theme The colors of windows.
/// \param accent The color of what is active.
/// \return That of marks and of the line around what has the focus: in dark
/// colors AfterStep's lighter one, twice as bright.
[[nodiscard]] ngui::gfx::Color mark_on(const Theme& theme,
                                       const ngui::gfx::Color& accent);

/// \param accent The color of what is active.
/// \return Text on it: AfterStep's white, or black on a light one.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace aftersteplook::details
