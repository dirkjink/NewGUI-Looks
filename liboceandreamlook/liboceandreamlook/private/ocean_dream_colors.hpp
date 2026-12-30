// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace oceandreamlook::details {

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

/// The blue of the original: what is chosen, the marks and progress bars.
inline constexpr ngui::gfx::Color water = hex(0x5F7CA8);
inline constexpr ngui::gfx::Color white = hex(0xFFFFFF);
inline constexpr ngui::gfx::Color black = hex(0x000000);

/// A surface of the look: one color in a line, with an edge inside the line
/// that is light above and at the left and darker below and at the right.
struct Face {
  ngui::gfx::Color line{};   ///< Around it.
  ngui::gfx::Color color{};  ///< The surface itself.
  ngui::gfx::Color light{};  ///< The lighter one of the edges.
  ngui::gfx::Color shade{};  ///< The darker one.
  bool sunken = false;       ///< Whether the edges are the other way around.
};

/// The colors of windows and controls (docs/ocean-dream-look.md, "Colors").
struct Theme {
  bool dark = false;              ///< Whether windows are dark.
  ngui::gfx::Color accent{};      ///< What takes the place of #water.
  ngui::gfx::Color paper{};       ///< Windows.
  ngui::gfx::Color ink{};         ///< Text and signs.
  ngui::gfx::Color gray{};        ///< Disabled text.
  ngui::gfx::Color field{};       ///< Text fields and lists.
  ngui::gfx::Color gray_field{};  ///< Disabled text fields.
  ngui::gfx::Color light{};       ///< The light edge of fields and menus.
  ngui::gfx::Color shade{};       ///< The other one, and the line below bars.
  ngui::gfx::Color line{};        ///< Around fields and menus.
  ngui::gfx::Color group{};       ///< Around groups.
  ngui::gfx::Color rule{};        ///< Separators.
  ngui::gfx::Color bar_light{};   ///< Below the line under a menu bar.
};

/// \param paper The color of windows.
/// \param accent The color that takes the place of the original's blue.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper,
                               const ngui::gfx::Color& accent);

/// What a surface has to say.
enum class State : std::uint8_t {
  rest,
  hover,    ///< Under the mouse.
  pressed,  ///< Held, or on.
  off,      ///< Disabled.
  off_on    ///< Disabled, and on.
};

/// \param theme The colors of windows.
/// \param state Its state.
/// \return Buttons, drop-downs and the titles of columns.
[[nodiscard]] Face button_face(const Theme& theme, State state);

/// \param theme The colors of windows.
/// \param state Its state; one that is pressed looks as under the mouse.
/// \return The handles of sliders and scroll bars, and the buttons of these.
[[nodiscard]] Face knob_face(const Theme& theme, State state);

/// \param theme The colors of windows.
/// \param state Its state.
/// \return The buttons beside a number.
[[nodiscard]] Face stepper_face(const Theme& theme, State state);

/// \param theme The colors of windows.
/// \param state Its state; #State::pressed is one that is on.
/// \return Check boxes and radio buttons, which have no line.
[[nodiscard]] Face mark_face(const Theme& theme, State state);

/// \param theme The colors of windows.
/// \param chosen Whether its page is shown.
/// \return A tab.
[[nodiscard]] Face tab_face(const Theme& theme, bool chosen);

/// \param theme The colors of windows.
/// \return The lanes of sliders, scroll bars and progress bars, without edges.
[[nodiscard]] Face lane_face(const Theme& theme);

/// \param theme The colors of windows.
/// \param disabled Whether it is disabled.
/// \return A text field or a list.
[[nodiscard]] Face field_face(const Theme& theme, bool disabled);

/// \param theme The colors of windows.
/// \param state The state of the drop-down.
/// \return The line that parts the arrow of a drop-down from its label.
[[nodiscard]] ngui::gfx::Color divider(const Theme& theme, State state);

/// \param accent A color that fills a row.
/// \return The text on it: nearly white as in the original, or black on a
/// light one.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace oceandreamlook::details
