// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <cstdint>

namespace oxygenlook::details {

/// A color in Oxygen's light and dark variant.
struct Shade {
  ngui::gfx::Color light;  ///< In the light variant.
  ngui::gfx::Color dark;   ///< In the dark variant.

  /// \param palette The palette drawn with.
  /// \return The color of the variant \a palette belongs to.
  [[nodiscard]] ngui::gfx::Color for_palette(
      const ngui::look::Palette& palette) const {
    return palette.is_dark() ? dark : light;
  }
};

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// The theme's accent color unless the system has another one: blue, in the
/// dark variant orange.
inline constexpr Shade own_accent{.light = hex(0x43ACE8),
                                  .dark = hex(0xF79F52)};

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

/// A color of the theme that belongs to its accent: with another accent, a tone
/// of that.
struct Tint {
  Shade own;   ///< With the theme's own accent.
  Tone light;  ///< What to make of another accent in the light variant.
  Tone dark;   ///< In the dark variant.

  /// \param accent The accent.
  /// \param palette The palette drawn with.
  /// \return The color in the variant \a palette belongs to.
  [[nodiscard]] ngui::gfx::Color of(const ngui::gfx::Color& accent,
                                    const ngui::look::Palette& palette) const {
    if (accent == own_accent.for_palette(palette)) {
      return own.for_palette(palette);
    }
    return toned(accent, palette.is_dark() ? dark : light);
  }
};

/// \param one An opaque color.
/// \param other Another one.
/// \return Their contrast as WCAG 2 defines it, 1 to 21.
[[nodiscard]] float contrast(const ngui::gfx::Color& one,
                             const ngui::gfx::Color& other);

/// \param accent An accent color.
/// \param dark Whether it is for the dark variant.
/// \return The color of text on it: the theme's, white or dark by the variant,
/// or the other one where that could not be read.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent,
                                       bool dark);

}  // namespace oxygenlook::details
