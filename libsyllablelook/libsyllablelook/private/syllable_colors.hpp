// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace syllablelook::details {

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

/// \param color A color.
/// \return How bright it is to the eye, 0 to 1.
[[nodiscard]] float brightness(const ngui::gfx::Color& color);

/// \param color An opaque color.
/// \return Whether text on it has to be black.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color);

inline constexpr ngui::gfx::Color white = hex(0xFFFFFF);
inline constexpr ngui::gfx::Color black = hex(0x000000);
/// The blue of the frame of the window with the focus.
inline constexpr ngui::gfx::Color frame_blue = hex(0x3E65AC);
/// The lighter one of a chosen item of a menu.
inline constexpr ngui::gfx::Color menu_blue = hex(0x6586F7);
/// The pale one of chosen rows and of progress bars.
inline constexpr ngui::gfx::Color row_blue = hex(0xBAC7E3);
/// The line around what has the keyboard focus.
inline constexpr ngui::gfx::Color focus_green = hex(0x00CC00);

/// A surface of the look: two lines lie around it. What is above and at the
/// left has the first color of each, the rest the last one.
struct Face {
  ngui::gfx::Color inside{};       ///< The surface.
  ngui::gfx::Color outer_first{};  ///< The outer line above and at the left.
  ngui::gfx::Color outer_last{};   ///< The same below and at the right.
  ngui::gfx::Color inner_first{};  ///< The inner line above and at the left.
  ngui::gfx::Color inner_last{};   ///< The same below and at the right.
};

/// The colors of windows and controls (docs/syllable-look.md, "Colors").
struct Theme {
  bool dark = false;               ///< Whether windows are dark.
  ngui::gfx::Color paper{};        ///< Windows and controls.
  ngui::gfx::Color light{};        ///< The light half of a line.
  ngui::gfx::Color shadow{};       ///< The dark one.
  ngui::gfx::Color edge{};         ///< The line around a raised surface.
  ngui::gfx::Color soft{};         ///< The light half inside a sunken one.
  ngui::gfx::Color page{};         ///< The outer line of tabs and their page.
  ngui::gfx::Color page_shadow{};  ///< The same below and at the right.
  ngui::gfx::Color lane{};         ///< The lanes of sliders and scroll bars.
  ngui::gfx::Color menu{};         ///< Menus and their bar.
  ngui::gfx::Color column{};       ///< The titles of columns.
  ngui::gfx::Color field{};        ///< Text fields.
  ngui::gfx::Color gray_field{};   ///< Disabled ones.
  ngui::gfx::Color list{};         ///< Lists.
  ngui::gfx::Color ink{};          ///< Text and signs.
  ngui::gfx::Color gray{};         ///< Disabled text.
  ngui::gfx::Color gray_arrow{};   ///< The arrow on a disabled button.
};

/// \param paper The color of windows.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper);

/// \param theme The colors of windows.
/// \param inside The color of the surface.
/// \return A surface that rises above the window, such as a button.
[[nodiscard]] Face raised_face(const Theme& theme,
                               const ngui::gfx::Color& inside);

/// \param theme The colors of windows.
/// \param inside The color of the surface.
/// \return One that lies deeper than the window, such as a text field or a
/// button that is held.
[[nodiscard]] Face sunken_face(const Theme& theme,
                               const ngui::gfx::Color& inside);

/// \param theme The colors of windows.
/// \return A tab, or the page of the tabs.
[[nodiscard]] Face page_face(const Theme& theme);

/// \param accent A color that fills an item or a row.
/// \return The text on it: black as in the original, or white on a dark one.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

/// \param accent A color that takes the place of #menu_blue.
/// \return The color that then takes the place of #row_blue.
[[nodiscard]] ngui::gfx::Color pale(const ngui::gfx::Color& accent);

/// A line that changes its color from above to below, and jumps in the middle.
struct Run {
  ngui::gfx::Color from{};    ///< Its first pixel.
  ngui::gfx::Color before{};  ///< The last one before the middle.
  ngui::gfx::Color after{};   ///< The first one after it.
  ngui::gfx::Color to{};      ///< Its last pixel.
};

/// The colors of a button in the title bar.
struct ButtonColors {
  ngui::gfx::Color top{};           ///< The outer line above.
  ngui::gfx::Color bottom{};        ///< The outer line below.
  Run sides{};                      ///< The outer line at the sides.
  ngui::gfx::Color inner_top{};     ///< The inner line above.
  ngui::gfx::Color inner_bottom{};  ///< The inner line below.
  ngui::gfx::Color corner{};        ///< Its two upper corners.
  ngui::gfx::Color corner_below{};  ///< The lower ones.
  Run inner_sides{};                ///< The inner line at the sides.
  ngui::gfx::Color first{};         ///< The first row of the surface.
  ngui::gfx::Color last{};          ///< The last one.
  ngui::gfx::Color sign{};          ///< The sign on it.
};

/// The colors of the frame of a window.
struct FrameColors {
  ngui::gfx::Color line{};     ///< The outermost line.
  ngui::gfx::Color light{};    ///< The line inside it, above and at the left.
  ngui::gfx::Color shadow{};   ///< The same below and at the right.
  ngui::gfx::Color first{};    ///< The first row of the title bar.
  ngui::gfx::Color last{};     ///< The last one, beside the line around the
                               ///< content.
  ngui::gfx::Color side{};     ///< The sides and below.
  ngui::gfx::Color content{};  ///< The line around the content.
  ButtonColors button{};       ///< The buttons.
  ButtonColors held{};         ///< One that is held.
};

/// \param accent The color of the frame: #frame_blue, or another one that
/// takes its place.
/// \return The frame of the window with the focus.
[[nodiscard]] FrameColors focused_frame(const ngui::gfx::Color& accent);

/// \param theme The colors of windows.
/// \param accent As for focused_frame(): a held button looks as there.
/// \return The frame of the other windows.
[[nodiscard]] FrameColors plain_frame(const Theme& theme,
                                      const ngui::gfx::Color& accent);

}  // namespace syllablelook::details
