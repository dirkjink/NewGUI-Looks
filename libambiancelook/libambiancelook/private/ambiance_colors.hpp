// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/palette.hpp>

#include <cstdint>

namespace ambiancelook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// Ambiance's orange, the accent color unless the system has another one.
inline constexpr ngui::gfx::Color orange = hex(0xF07746);

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// How a color of the theme follows from the accent: factors on its lightness
/// and its saturation (HSL).
struct Tone {
  float lightness;   ///< The factor on the lightness.
  float saturation;  ///< The factor on the saturation.
};

/// \param color An opaque color.
/// \param tone What to make of it.
/// \param lightest The lightness the result does not exceed, 0 to 1.
/// \return The color of the same hue.
[[nodiscard]] ngui::gfx::Color toned(const ngui::gfx::Color& color, Tone tone,
                                     float lightest = 1);

/// A color of the theme that belongs to its orange: with another accent, a tone
/// of that.
struct Tint {
  ngui::gfx::Color own;  ///< With the theme's orange.
  Tone tone;             ///< What to make of another accent.

  /// \param accent The accent.
  /// \return The color.
  [[nodiscard]] ngui::gfx::Color of(const ngui::gfx::Color& accent) const {
    return accent == orange ? own : toned(accent, tone);
  }
};

/// \param one An opaque color.
/// \param other Another one.
/// \return Their contrast as WCAG 2 defines it, 1 to 21.
[[nodiscard]] float contrast(const ngui::gfx::Color& one,
                             const ngui::gfx::Color& other);

/// \param accent An accent color.
/// \return The color of text on it: the theme's white, dark or white on another
/// accent.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

/// A soft shadow, described as CSS does (box-shadow).
struct Shadow {
  float drop;     ///< How far it lies below its shape.
  float blur;     ///< The blur radius; it fades out this far from its edge.
  float spread;   ///< How much larger than its shape it is on every side.
  float opacity;  ///< The opacity of its black.

  /// \return How far it reaches beyond the sides of its shape.
  [[nodiscard]] float reach() const { return blur + spread; }
};

/// Draws \a shadow of \a shape as rings of falling opacity, since the canvas
/// has no blur. It also lies under the edge of \a shape, which the caller
/// draws over it.
/// \param canvas The canvas to draw on.
/// \param shape The shape that throws the shadow.
/// \param shadow The shadow.
void draw_shadow(ngui::gfx::Canvas& canvas, const ngui::gfx::RRect& shape,
                 const Shadow& shadow);

}  // namespace ambiancelook::details
