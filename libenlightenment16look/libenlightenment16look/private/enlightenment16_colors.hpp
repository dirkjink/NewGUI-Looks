// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace enlightenment16look::details {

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

/// The colors of windows and controls (docs/enlightenment16-look.md, "Colors").
struct Theme {
  bool dark = false;            ///< Whether windows are dark.
  ngui::gfx::Color paper{};     ///< Windows and menus.
  ngui::gfx::Color top{};       ///< The upper end of a surface.
  ngui::gfx::Color bottom{};    ///< Its lower end.
  ngui::gfx::Color idle_top{};  ///< The upper end of a title bar without focus.
  ngui::gfx::Color idle_bottom{};  ///< Its lower end.
  ngui::gfx::Color item_top{};     ///< The upper end of a chosen menu item.
  ngui::gfx::Color item_bottom{};  ///< Its lower end.
  ngui::gfx::Color bar{};          ///< The middle of the bar below a window.
  ngui::gfx::Color line{};         ///< The line around everything.
  ngui::gfx::Color edge{};         ///< Above and below a chosen menu item.
  ngui::gfx::Color ink{};          ///< Text and arrows.
  ngui::gfx::Color sign{};         ///< The mark of a check box.
  ngui::gfx::Color field{};        ///< Text fields and lists.
  ngui::gfx::Color gray{};         ///< Disabled text.
  ngui::gfx::Color rule{};         ///< Above and at the left of a group.
  ngui::gfx::Color soft_rule{};    ///< Below and at its right.
};

/// \param paper The color of windows.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper);

/// \param color The accent or a shade of it.
/// \return The color of text on it: dark, or white where that would not do.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace enlightenment16look::details
