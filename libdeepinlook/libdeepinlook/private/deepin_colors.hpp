// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/palette.hpp>

#include <cstdint>

namespace deepinlook::details {

/// A color in Deepin's light and dark variant.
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

/// Deepin's blue, the accent color unless the system has another one.
inline constexpr Shade blue{.light = hex(0x0081FF), .dark = hex(0x024CCA)};

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// \param color An opaque color.
/// \param by How much lighter to make it: 0 to 1 of the way to white, or 0 to
/// -1 of the way to black, as Deepin's toolkit counts (HSL).
/// \return The color of the same hue and saturation.
[[nodiscard]] ngui::gfx::Color lightened(const ngui::gfx::Color& color,
                                         float by);

/// A tone of the accent in Deepin's light and dark variant.
struct Tone {
  float light;  ///< lightened() by this in the light variant.
  float dark;   ///< lightened() by this in the dark variant.

  /// \param accent The accent.
  /// \param palette The palette drawn with.
  /// \return The tone of \a accent in the variant \a palette belongs to.
  [[nodiscard]] ngui::gfx::Color of(const ngui::gfx::Color& accent,
                                    const ngui::look::Palette& palette) const {
    return lightened(accent, palette.is_dark() ? dark : light);
  }
};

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
  /// How far its shape begins and ends inside the other one, above and below:
  /// deepin's shadows are lower than what throws them.
  float inset;

  /// \return How far it reaches beyond the sides of its shape.
  [[nodiscard]] float reach() const { return blur + spread; }
};

/// The shadow of a window with the focus, from the line around it.
inline constexpr Shadow active_shadow{
    .drop = 11, .blur = 32, .spread = 9, .opacity = 0.349F, .inset = 11};
/// The shadow of a window without the focus.
inline constexpr Shadow inactive_shadow{
    .drop = 11, .blur = 28, .spread = 12, .opacity = 0.149F, .inset = 11};

/// Draws \a shadow of \a shape as rings of falling opacity, since the canvas
/// has no blur. It also lies under the edge of \a shape, which the caller
/// draws over it.
/// \param canvas The canvas to draw on.
/// \param shape The shape that throws the shadow.
/// \param shadow The shadow.
void draw_shadow(ngui::gfx::Canvas& canvas, const ngui::gfx::RRect& shape,
                 const Shadow& shadow);

}  // namespace deepinlook::details
