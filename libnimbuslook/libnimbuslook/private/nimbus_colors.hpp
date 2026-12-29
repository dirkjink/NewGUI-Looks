// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace nimbuslook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// The blue of what is chosen in Nimbus. An accent takes its place.
inline constexpr ngui::gfx::Color own_accent = hex(0x39698A);
/// The gray of Nimbus' controls. The dark variant has another one.
inline constexpr ngui::gfx::Color own_gray = hex(0xA9B0BE);
/// The orange of what is done.
inline constexpr ngui::gfx::Color own_orange = hex(0xBF6204);

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// Nimbus makes its colors from a few others, each as far from its origin in
/// hue, saturation and brightness as everywhere.
/// \param color A color that belongs to \a from.
/// \param from What it was made from.
/// \param to What takes the place of \a from.
/// \return The color that belongs to \a to.
[[nodiscard]] ngui::gfx::Color shifted(const ngui::gfx::Color& color,
                                       const ngui::gfx::Color& from,
                                       const ngui::gfx::Color& to);

/// The few colors everything is drawn in; the others follow from them.
struct Theme {
  ngui::gfx::Color panel{};   ///< Windows.
  ngui::gfx::Color text{};    ///< Text and signs.
  ngui::gfx::Color base{};    ///< Lists and text fields.
  ngui::gfx::Color line{};    ///< Lines around lists and below bars.
  ngui::gfx::Color focus{};   ///< The ring of the focus.
  ngui::gfx::Color accent{};  ///< What is chosen.
  ngui::gfx::Color gray{};    ///< What gray surfaces are made from.
  bool dark = false;          ///< Whether windows are dark.

  /// \param color A gray measured in Nimbus.
  /// \return The one that belongs to this theme.
  [[nodiscard]] ngui::gfx::Color from_gray(const ngui::gfx::Color& color) const;
  /// \param color A blue measured in Nimbus.
  /// \return The one that belongs to this theme's accent.
  [[nodiscard]] ngui::gfx::Color from_blue(const ngui::gfx::Color& color) const;
  /// \param part How much of white is seen, 0 to 1; dark windows shine less.
  /// \return A light on a window.
  [[nodiscard]] ngui::gfx::Color light(float part) const;
};

/// The colors of a surface from its start to its end, above to below or left
/// to right.
struct Face {
  ngui::gfx::Color start{};
  ngui::gfx::Color second{};
  ngui::gfx::Color third{};
  ngui::gfx::Color end{};
  float second_at = 0.17F;  ///< Where the second color is, 0 to 1.
  float third_at = 0.64F;   ///< Where the third one is.
};

/// The colors of a line around a surface.
struct Edge {
  ngui::gfx::Color start{};  ///< Above.
  ngui::gfx::Color end{};    ///< Below.
};

/// A surface with the line around it.
struct Skin {
  Face face;
  Edge edge;
};

/// What a surface is for.
enum class Surface : std::uint8_t {
  gray,  ///< Buttons.
  blue,  ///< Default buttons, ends of drop-downs, thumbs and what is on.
  on     ///< Buttons that stay down.
};

/// What the mouse does with it.
enum class Tone : std::uint8_t { rest, hover, pressed };

/// \param theme The colors drawn with.
/// \param surface What the surface is for.
/// \param tone What the mouse does with it.
/// \return Its colors.
[[nodiscard]] Skin skin_of(const Theme& theme, Surface surface,
                           Tone tone = Tone::rest);

/// \param theme The colors drawn with.
/// \param skin The colors of a control.
/// \return Those it has when it is disabled: little more than the window's.
[[nodiscard]] Skin disabled_skin(const Theme& theme, const Skin& skin);

/// \param theme The colors drawn with.
/// \return The color of disabled text.
[[nodiscard]] ngui::gfx::Color disabled_color(const Theme& theme);

/// \param color An opaque color.
/// \return The color of text on it: white on the blue of Nimbus and what is as
/// dark, or black.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace nimbuslook::details
