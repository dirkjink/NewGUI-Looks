// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace qtcurvelook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// The blue of what is chosen in KDE 4. An accent takes its place.
inline constexpr ngui::gfx::Color own_accent = hex(0x43ACE8);

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// The rule by which every color of the look follows from another one.
/// \param color A color.
/// \param factor What its lightness and its saturation are multiplied by.
/// \return The shade, as opaque as \a color.
[[nodiscard]] ngui::gfx::Color shade(const ngui::gfx::Color& color,
                                     float factor);

/// The factors of the shades (docs/qtcurve-look.md, "Shades").
namespace factor {
inline constexpr float line = 0.748F;  ///< Lines around what they shade.
inline constexpr float thumb_line =
    0.783F;                              ///< The accent at thumbs and titles.
inline constexpr float strong = 0.84F;   ///< The accent as a line or sign.
inline constexpr float light = 1.157F;   ///< The light line inside a box.
inline constexpr float glow = 1.067F;    ///< The accent around a control.
inline constexpr float below = 1.055F;   ///< The light line below a hollow.
inline constexpr float group = 0.986F;   ///< The surface of a group.
inline constexpr float shadow = 0.945F;  ///< The dark line beside a box.
}  // namespace factor

/// The few colors everything is drawn in; the others are shades of them.
struct Theme {
  ngui::gfx::Color panel{};   ///< Windows.
  ngui::gfx::Color button{};  ///< Buttons and thumbs.
  ngui::gfx::Color text{};    ///< Text and signs.
  ngui::gfx::Color base{};    ///< Lists and text fields.
  ngui::gfx::Color accent{};  ///< What is chosen.
  bool dark = false;          ///< Whether windows are dark.

  /// \return The color of lines on a window.
  [[nodiscard]] ngui::gfx::Color line() const {
    return shade(panel, factor::line);
  }
};

/// The colors of a surface at its two ends, above to below or left to right.
struct Face {
  ngui::gfx::Color start{};
  ngui::gfx::Color end{};
};

/// \param color What the surface is made from.
/// \param from The factor of its shade at the start.
/// \param to The one at the end.
/// \return The surface.
[[nodiscard]] Face face_of(const ngui::gfx::Color& color, float from, float to);

/// The surface of a box and its lines.
struct Skin {
  Face face;
  ngui::gfx::Color line{};   ///< Around it.
  ngui::gfx::Color light{};  ///< Inside, above and at the left; none if clear.
};

/// What the mouse does with a control. What is on looks pressed.
enum class Tone : std::uint8_t { rest, hover, pressed };

/// \param color What the box is made from: a button's color or a window's.
/// \param tone What the mouse does with it.
/// \return The colors of a raised box, or of one that is held.
[[nodiscard]] Skin skin_of(const ngui::gfx::Color& color,
                           Tone tone = Tone::rest);

/// \param theme The colors drawn with.
/// \return The color of disabled text.
[[nodiscard]] ngui::gfx::Color disabled_color(const Theme& theme);

/// \param color An opaque color.
/// \return The color of text on it: white on the blue of KDE and what is as
/// dark, or black.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace qtcurvelook::details
