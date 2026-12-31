// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief What the looks compute their colors with.

#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <cstdint>

namespace lookcommon {

/// A color of a look in its light and in its dark variant.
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

/// A color written as 0xRRGGBB.
/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// A color on another one.
/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// A mixture of two colors.
/// \param from A color.
/// \param to Another one.
/// \param part How much of \a to there is, 0 to 1.
/// \return The mixture, as opaque as \a from.
[[nodiscard]] ngui::gfx::Color mix(const ngui::gfx::Color& from,
                                   const ngui::gfx::Color& to, float part);

/// How bright a color looks on a screen, as WCAG 2 computes it.
/// \param color An opaque color.
/// \return Its relative luminance, from 0 for black to 1 for white.
[[nodiscard]] float luminance(const ngui::gfx::Color& color);

/// How well a color can be told from another one, as WCAG 2 computes it.
/// \param one An opaque color.
/// \param other Another one, in any order.
/// \return Their contrast ratio, from 1 to 21.
[[nodiscard]] float contrast(const ngui::gfx::Color& one,
                             const ngui::gfx::Color& other);

/// Whether a color is light, so that text on it has to be dark.
/// \param color A color.
/// \param middle The brightness from which on it is light.
/// \return Whether it is.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color, float middle = 0.5F);

/// Lightens or darkens a color as GTK+ 2 does.
/// \param color A color.
/// \param factor The factor on its lightness and its saturation.
/// \return The color with the same hue, as opaque as \a color.
[[nodiscard]] ngui::gfx::Color shade(const ngui::gfx::Color& color,
                                     float factor);

/// How a color differs from the one it is derived from.
struct Tone {
  float lightness;   ///< The factor on the lightness.
  float saturation;  ///< The factor on the saturation.
};

/// A color derived from another one.
/// \param color A color.
/// \param tone How it differs.
/// \param lightest The most lightness it may have.
/// \return The color with the same hue, as opaque as \a color.
[[nodiscard]] ngui::gfx::Color toned(const ngui::gfx::Color& color, Tone tone,
                                     float lightest = 1);

/// A lighter or darker color with the same hue and saturation.
/// \param color A color.
/// \param lightness The factor on the lightness.
/// \param lightest The most lightness it may have.
/// \return The color, as opaque as \a color.
[[nodiscard]] ngui::gfx::Color toned(const ngui::gfx::Color& color,
                                     float lightness, float lightest = 1);

}  // namespace lookcommon
