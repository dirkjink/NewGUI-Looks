// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace aginggorillalook::details {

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

/// The colors of windows and controls (docs/aginggorilla-look.md, "Colors").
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

/// Where the second color of a surface is.
enum class Flow : std::uint8_t {
  down,    ///< At the bottom.
  right,   ///< At the right.
  corner,  ///< At the lower right, as on the round buttons of a window.
  stripes  ///< In every other row, as behind the title of a window.
};

/// A surface that gets from one color to another, or has stripes of the two,
/// with a line on each side.
struct Face {
  ngui::gfx::Color from{};
  ngui::gfx::Color to{};
  ngui::gfx::Color light{};  ///< The line above and at the left.
  ngui::gfx::Color shade{};  ///< The line below and at the right.
  bool has_edge = false;     ///< Whether it has the two.
  Flow flow = Flow::down;
};

/// The gold of the round buttons.
inline constexpr ngui::gfx::Color gold = hex(0xF1AA11);
/// The stripes behind the title.
inline constexpr ngui::gfx::Color slate = hex(0x494D59);
inline constexpr ngui::gfx::Color light_slate = hex(0x515961);
/// The border around a window: the line inside the black one above and at the
/// left, and the rest.
inline constexpr ngui::gfx::Color border_shade = hex(0xA9A9A9);
inline constexpr ngui::gfx::Color border = hex(0xD3D3D3);
inline constexpr ngui::gfx::Color white = hex(0xFFFFFF);
inline constexpr ngui::gfx::Color black = hex(0x000000);

/// \param color A color.
/// \param factor What to multiply its channels with.
/// \return A lighter or a darker one.
[[nodiscard]] ngui::gfx::Color toned(const ngui::gfx::Color& color,
                                     float factor);

/// \param paper The color of windows.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper);

/// \param theme The colors of windows.
/// \return Buttons, and the titles of columns.
[[nodiscard]] Face button_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return A button under the mouse, lighter.
[[nodiscard]] Face hover_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return A button that is held.
[[nodiscard]] Face pressed_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return What is on but disabled.
[[nodiscard]] Face gray_face(const Theme& theme);

/// \param color A color.
/// \return A surface that has it everywhere, without lines.
[[nodiscard]] Face plain_face(const ngui::gfx::Color& color);

/// \return The title bar: what is chosen or on.
[[nodiscard]] Face title_face();

/// \param color The color of what is active, such as gold.
/// \param flow Where it is darker.
/// \return The round buttons of a window in it, and all else in that color.
[[nodiscard]] Face accent_face(const ngui::gfx::Color& color,
                               Flow flow = Flow::corner);

/// \return The border around a window: the bar between two views.
[[nodiscard]] Face frame_face();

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
/// \return The signs on it: white as in the original, or black on a very
/// light one.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace aginggorillalook::details
