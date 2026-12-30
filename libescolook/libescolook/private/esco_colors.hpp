// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace escolook::details {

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

/// \param color An opaque color.
/// \return Whether text on it has to be black.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color);

/// The colors of windows and controls (docs/esco-look.md, "Colors").
struct Theme {
  bool dark = false;         ///< Whether windows are dark.
  ngui::gfx::Color paper{};  ///< Windows.
  ngui::gfx::Color ink{};    ///< Text and signs on them, and on buttons.
  ngui::gfx::Color field{};  ///< Text fields and lists.
  ngui::gfx::Color gray{};   ///< Disabled text.
  ngui::gfx::Color rule{};   ///< Around groups, and between controls.
  ngui::gfx::Color line{};   ///< Around controls, and around the content.
  ngui::gfx::Color slot{};   ///< The lanes of scroll bars.
  ngui::gfx::Color light{};  ///< The upper and the left edge of a button.
  ngui::gfx::Color shade{};  ///< The lower and the right edge of a button.
};

/// A surface that gets from one color at the top to another at the bottom, with
/// a line on each side.
struct Face {
  ngui::gfx::Color from{};
  ngui::gfx::Color to{};
  ngui::gfx::Color light{};  ///< The line above and at the left.
  ngui::gfx::Color shade{};  ///< The line below and at the right.
  bool has_edge = false;     ///< Whether it has the two.
};

/// The color of chosen things in GTK 2, which Esco makes its frames of.
inline constexpr ngui::gfx::Color blue = hex(0x4B6983);
/// The surface behind the title and the signs of a window with the focus.
inline constexpr ngui::gfx::Color white = hex(0xFFFFFF);
inline constexpr ngui::gfx::Color black = hex(0x000000);

/// \param color A color.
/// \param factor What to multiply its lightness and its saturation with.
/// \return The shade GTK 2 makes of it.
[[nodiscard]] ngui::gfx::Color toned(const ngui::gfx::Color& color,
                                     float factor);

/// \param paper The color of windows.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper);

/// \param theme The colors of windows.
/// \return Buttons, and the titles of columns.
[[nodiscard]] Face button_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return A button under the mouse, as those of a window.
[[nodiscard]] Face hover_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return A button that is held, as those of a window.
[[nodiscard]] Face pressed_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return What is on but disabled.
[[nodiscard]] Face gray_face(const Theme& theme);

/// \param color A color.
/// \return A surface that has it everywhere, without lines.
[[nodiscard]] Face plain_face(const ngui::gfx::Color& color);

/// \param color The color of what is active.
/// \return The title bar in it: what is chosen or on, progress bars.
[[nodiscard]] Face accent_face(const ngui::gfx::Color& color);

/// \param color The color of what is active.
/// \return The frame around a window in it: the handles of scroll bars and
/// sliders, and the bar between two views.
[[nodiscard]] Face frame_face(const ngui::gfx::Color& color);

/// \param face A surface.
/// \return The same with its colors and its lines exchanged.
[[nodiscard]] Face turned(const Face& face);

/// \param theme The colors of windows.
/// \param accent The color of what is active.
/// \return That of the line around what has the focus: in dark colors a
/// lighter one.
[[nodiscard]] ngui::gfx::Color mark_on(const Theme& theme,
                                       const ngui::gfx::Color& accent);

/// \param accent The color of what is active.
/// \return Text on it: white, or black on a light one.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace escolook::details
