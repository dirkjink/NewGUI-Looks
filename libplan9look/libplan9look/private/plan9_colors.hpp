// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace plan9look::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// The colors of a scheme that are the same with every accent color
/// (docs/plan9-look.md, "Colors").
struct Theme {
  ngui::gfx::Color paper{};       ///< Windows and controls.
  ngui::gfx::Color ink{};         ///< Lines and text.
  ngui::gfx::Color gray{};        ///< What is disabled.
  ngui::gfx::Color pressed{};     ///< A pressed control.
  ngui::gfx::Color on{};          ///< A button that is on.
  ngui::gfx::Color on_text{};     ///< The text on it.
  ngui::gfx::Color page{};        ///< Lists and documents.
  ngui::gfx::Color chosen{};      ///< A chosen row or text on it.
  ngui::gfx::Color trough{};      ///< A scroll bar.
  ngui::gfx::Color tag{};         ///< Title bars and menu bars.
  ngui::gfx::Color tag_line{};    ///< The line below them, and their boxes.
  ngui::gfx::Color tag_chosen{};  ///< What is chosen in them.
  ngui::gfx::Color bar_line{};    ///< The line below a menu bar.
  ngui::gfx::Color tab{};         ///< The chosen tab.
};

/// The colors of rio, Acme and the libraries for controls.
inline constexpr Theme light_theme{.paper = hex(0xFFFFFF),
                                   .ink = hex(0x000000),
                                   .gray = hex(0x999999),
                                   .pressed = hex(0x777777),
                                   .on = hex(0xFFFF00),
                                   .on_text = hex(0x000000),
                                   .page = hex(0xFFFFEA),
                                   .chosen = hex(0xEEEE9E),
                                   .trough = hex(0x99994C),
                                   .tag = hex(0xEAFFFF),
                                   .tag_line = hex(0x8888CC),
                                   .tag_chosen = hex(0x9EEEEE),
                                   .bar_line = hex(0x000000),
                                   .tab = hex(0xFFFF00)};

/// Those of rio with the option -b, and what follows from them for the rest.
inline constexpr Theme dark_theme{.paper = hex(0x000000),
                                  .ink = hex(0xFFFFFF),
                                  .gray = hex(0x666666),
                                  .pressed = hex(0x777777),
                                  .on = hex(0x8888CC),
                                  .on_text = hex(0x000000),
                                  .page = hex(0x000000),
                                  .chosen = hex(0x8888CC),
                                  .trough = hex(0x666666),
                                  .tag = hex(0x222222),
                                  .tag_line = hex(0x666666),
                                  .tag_chosen = hex(0x8888CC),
                                  .bar_line = hex(0x666666),
                                  .tab = hex(0x52527A)};

/// \param paper The color of a window.
/// \return The theme such windows belong to: the light or the dark one.
[[nodiscard]] const Theme& theme_for(const ngui::gfx::Color& paper);

/// \param accent The color of an active window's frame.
/// \param dark Whether the window is dark.
/// \return That of an inactive one's: paler, or almost black.
[[nodiscard]] ngui::gfx::Color inactive_frame(const ngui::gfx::Color& accent,
                                              bool dark);

}  // namespace plan9look::details
