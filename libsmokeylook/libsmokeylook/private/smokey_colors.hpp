// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace smokeylook::details {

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

/// The blue of the original: its chosen rows and the line of the focus.
inline constexpr ngui::gfx::Color smoke = hex(0x8A8AA0);
inline constexpr ngui::gfx::Color white = hex(0xFFFFFF);
inline constexpr ngui::gfx::Color black = hex(0x000000);

/// The colors of windows and controls (docs/smokey-look.md, "Colors").
struct Theme {
  bool dark = false;              ///< Whether windows are dark.
  ngui::gfx::Color accent{};      ///< What takes the place of #smoke.
  ngui::gfx::Color paper{};       ///< Windows.
  ngui::gfx::Color stripe{};      ///< Every fourth row of menus and frames.
  ngui::gfx::Color ink{};         ///< Text and signs.
  ngui::gfx::Color gray{};        ///< Disabled text.
  ngui::gfx::Color field{};       ///< Text fields and lists.
  ngui::gfx::Color gray_field{};  ///< Disabled text fields.
  ngui::gfx::Color light{};       ///< The light edge of a relief.
  ngui::gfx::Color soft{};        ///< The line inside it.
  ngui::gfx::Color shade{};       ///< The dark edge of a relief, and rules.
  ngui::gfx::Color edge{};        ///< The darkest line of a relief.
  ngui::gfx::Color shadow{};      ///< Beside check boxes.
};

/// The direction in which the colors of a surface follow each other.
enum class Flow : std::uint8_t {
  down,   ///< From the top.
  right,  ///< From the left.
  corner  ///< From the upper left.
};

/// A surface of the look: "smoked glass" in a line.
struct Face {
  static constexpr std::size_t count = 4;  ///< How many colors there are.
  ngui::gfx::Color line{};                 ///< Around it.
  std::array<ngui::gfx::Color, count> colors{};
  std::array<float, count> offsets{};  ///< Where they are, 0 to 1.
  Flow flow = Flow::down;
  float glow = 0;  ///< How much white there is at the left, or #line if < 0.
  float dusk = 0;  ///< How much darker it is at the right.
  bool stripes = false;  ///< Whether every fourth row is a bit darker.
};

/// \param paper The color of windows.
/// \param accent The color that takes the place of the original's blue.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper,
                               const ngui::gfx::Color& accent);

/// \param original A color of the original with a trace of its blue.
/// \param accent The color that takes the place of #smoke.
/// \return The color in the tone of \a accent, as bright as \a original; with
/// #smoke itself \a original.
[[nodiscard]] ngui::gfx::Color tinted(const ngui::gfx::Color& original,
                                      const ngui::gfx::Color& accent);

/// \param theme The colors of windows.
/// \return Buttons, drop-downs and the titles of columns.
[[nodiscard]] Face button_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return Those under the mouse, and the chosen item of a menu.
[[nodiscard]] Face hover_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return Those that are held or on.
[[nodiscard]] Face pressed_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return The handles of sliders and scroll bars, the buttons of these, and
/// marks that are on.
[[nodiscard]] Face knob_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return The same when disabled.
[[nodiscard]] Face gray_knob_face(const Theme& theme);

/// \param theme The colors of windows.
/// \param flow The direction across the lane.
/// \return The lanes of sliders and scroll bars.
[[nodiscard]] Face lane_face(const Theme& theme, Flow flow);

/// \param theme The colors of windows.
/// \param chosen Whether its page is shown.
/// \return A tab.
[[nodiscard]] Face tab_face(const Theme& theme, bool chosen);

/// \param color A color.
/// \param line That of the line around it.
/// \return A surface that has it everywhere.
[[nodiscard]] Face plain_face(const ngui::gfx::Color& color,
                              const ngui::gfx::Color& line);

/// \param theme The colors of windows.
/// \return The line around windows and what has the color of the title bar.
[[nodiscard]] ngui::gfx::Color frame_line(const Theme& theme);

/// The upper, light part of the title bar and the lower one, from which the
/// first is parted by an edge.
struct TitleFaces {
  Face upper{};
  Face lower{};
};

/// \param theme The colors of windows.
/// \return The title bar.
[[nodiscard]] TitleFaces title_faces(const Theme& theme);

/// \param theme The colors of windows.
/// \return The cross and the dot on what is on.
[[nodiscard]] ngui::gfx::Color mark_color(const Theme& theme);

/// \param accent A color that fills a row.
/// \return The text on it: white as in the original, or black on a light one.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace smokeylook::details
