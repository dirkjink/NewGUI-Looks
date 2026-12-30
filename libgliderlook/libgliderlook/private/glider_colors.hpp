// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace gliderlook::details {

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

/// GTK's way to a lighter or darker color, by which the theme makes all of its
/// edges: the lightness and the saturation of the color times a factor.
/// \param color An opaque color.
/// \param factor Below 1 for a darker color, above 1 for a lighter one.
/// \return The color made of it.
[[nodiscard]] ngui::gfx::Color shade(const ngui::gfx::Color& color,
                                     float factor);

/// \param color A color.
/// \return How bright it is to the eye, 0 to 1.
[[nodiscard]] float brightness(const ngui::gfx::Color& color);

/// \param color An opaque color.
/// \return Whether text on it has to be black.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color);

/// The blue of the original: what is chosen, the focus, progress bars and the
/// frame of the window with the focus.
inline constexpr ngui::gfx::Color steel = hex(0x7590AE);
inline constexpr ngui::gfx::Color white = hex(0xFFFFFF);
inline constexpr ngui::gfx::Color black = hex(0x000000);

/// A surface of the look: it gets a bit darker from one side to the other, and
/// two lines lie around it. Of a raised one the outer line is dark below and at
/// the right and the inner one light above and at the left; of a sunken one the
/// other way around. The other halves of both have a color between the two.
struct Face {
  ngui::gfx::Color upper{};  ///< Where the surface begins.
  ngui::gfx::Color lower{};  ///< Where it ends.
  ngui::gfx::Color light{};  ///< The light half of its lines.
  ngui::gfx::Color dark{};   ///< The dark one.
  ngui::gfx::Color line{};   ///< What is between these.
  bool sunken = false;       ///< Whether it is pressed in.
};

/// \param color The color of a surface.
/// \param sunken Whether it is pressed in.
/// \return The surface with a gradient and the edges that go with it.
[[nodiscard]] Face shaded_face(const ngui::gfx::Color& color,
                               bool sunken = false);

/// \param edges The color the edges are made of.
/// \param color The color of the surface.
/// \param sunken Whether it is pressed in.
/// \return The surface in one color.
[[nodiscard]] Face plain_face(const ngui::gfx::Color& edges,
                              const ngui::gfx::Color& color, bool sunken);

/// The colors of windows and controls (docs/glider-look.md, "Colors").
struct Theme {
  bool dark = false;              ///< Whether windows are dark.
  ngui::gfx::Color accent{};      ///< What takes the place of #steel.
  ngui::gfx::Color paper{};       ///< Windows, and controls at rest.
  ngui::gfx::Color hover{};       ///< Controls under the mouse.
  ngui::gfx::Color pressed{};     ///< Those that are held or on, and lanes.
  ngui::gfx::Color ink{};         ///< Text and signs.
  ngui::gfx::Color gray{};        ///< Disabled ones.
  ngui::gfx::Color field{};       ///< Text fields and lists.
  ngui::gfx::Color gray_field{};  ///< Disabled text fields.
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
/// \param chosen Whether its page is shown.
/// \return A tab.
[[nodiscard]] Face tab_face(const Theme& theme, bool chosen);

/// \param theme The colors of windows.
/// \param disabled Whether it is that of something disabled, or of a progress
/// bar.
/// \return The lanes of sliders, scroll bars and progress bars.
[[nodiscard]] Face lane_face(const Theme& theme, bool disabled);

/// \param theme The colors of windows.
/// \param disabled Whether it is disabled.
/// \return A text field, a list or a check box.
[[nodiscard]] Face field_face(const Theme& theme, bool disabled);

/// \param accent A color that fills a row.
/// \return The text on it: white as in the original, or black on a light one.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

/// The colors of the frame of a window with the focus.
struct FrameColors {
  ngui::gfx::Color light{};   ///< The line inside the outer one, above.
  ngui::gfx::Color shade{};   ///< The same at the right and below.
  ngui::gfx::Color upper{};   ///< Where the title bar begins.
  ngui::gfx::Color lower{};   ///< Where it ends, and the sides begin.
  ngui::gfx::Color side{};    ///< Where the sides end.
  ngui::gfx::Color corner{};  ///< The upper corners of the line around the
                              ///< content.
  ngui::gfx::Color corner_below{};  ///< The lower ones.
};

/// \param theme The colors of windows.
/// \return The colors of the frame.
[[nodiscard]] FrameColors frame_colors(const Theme& theme);

}  // namespace gliderlook::details
