// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/palette.hpp>

#include <cstdint>

namespace ukuilook::details {

/// A color in UKUI's light and dark variant.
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

/// UKUI's blue, the accent color unless the system has another one.
inline constexpr ngui::gfx::Color blue = hex(0x3790FA);

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// The theme gets most of its tones by laying black (in the light variant) or
/// white (in the dark one) over what is below, in these strengths.
inline constexpr float veil_hover_row = 0.05F;
inline constexpr float veil_disabled = 0.077F;
inline constexpr float veil_rest = 0.1F;
inline constexpr float veil_hover = 0.15F;
inline constexpr float veil_pressed = 0.2F;

/// \param color An opaque color.
/// \param palette The palette drawn with, which says the variant.
/// \param by The opacity of the black or white over it.
/// \return The color with the veil over it.
[[nodiscard]] ngui::gfx::Color veiled(const ngui::gfx::Color& color,
                                      const ngui::look::Palette& palette,
                                      float by);

/// \param one An opaque color.
/// \param other Another one.
/// \return Their contrast as WCAG 2 defines it, 1 to 21.
[[nodiscard]] float contrast(const ngui::gfx::Color& one,
                             const ngui::gfx::Color& other);

/// \param accent An accent color.
/// \return The color of text on it: the theme's white, but dark on an accent
/// too light for it.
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

/// A shadow in UKUI's light and dark variant.
struct ShadowShade {
  Shadow light;  ///< In the light variant.
  Shadow dark;   ///< In the dark variant.

  /// \param palette The palette drawn with.
  /// \return The shadow of the variant \a palette belongs to.
  [[nodiscard]] const Shadow& for_palette(
      const ngui::look::Palette& palette) const {
    return palette.is_dark() ? dark : light;
  }
};

/// The shadow of a window with the focus.
inline constexpr ShadowShade active_shadow{
    .light = {.drop = 22, .blur = 34, .spread = 0, .opacity = 0.315F},
    .dark = {.drop = 30, .blur = 86, .spread = -1, .opacity = 0.415F}};
/// The shadow of a window without the focus.
inline constexpr ShadowShade inactive_shadow{
    .light = {.drop = 15, .blur = 22, .spread = 0, .opacity = 0.214F},
    .dark = {.drop = 25, .blur = 70, .spread = 6, .opacity = 0.252F}};

/// Draws \a shadow of \a shape as rings of falling opacity, since the canvas
/// has no blur. It also lies under the edge of \a shape, which the caller
/// draws over it.
/// \param canvas The canvas to draw on.
/// \param shape The shape that throws the shadow.
/// \param shadow The shadow.
void draw_shadow(ngui::gfx::Canvas& canvas, const ngui::gfx::RRect& shape,
                 const Shadow& shadow);

}  // namespace ukuilook::details
