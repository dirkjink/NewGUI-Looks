// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/palette.hpp>

#include <cstdint>

namespace enlightenmentlook::details {

/// A color in Enlightenment's light and dark variant.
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

/// The accent colors of the theme's two variants, used unless the system has
/// another one: gray in the light variant, blue in the dark one.
inline constexpr Shade accents{.light = hex(0x778899), .dark = hex(0x3399FF)};

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// \param one An opaque color.
/// \param other Another one.
/// \return Their contrast as WCAG 2 defines it, 1 to 21.
[[nodiscard]] float contrast(const ngui::gfx::Color& one,
                             const ngui::gfx::Color& other);

/// The color of text and signs on the accent and on what the mouse holds.
inline constexpr Shade strong_text{.light = hex(0xE0E0E0),
                                   .dark = hex(0xFFFFFF)};

/// \param palette The palette drawn with.
/// \param accent An accent color.
/// \return The color of text on it: strong_text, but dark on an accent too
/// light for it.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::look::Palette& palette,
                                       const ngui::gfx::Color& accent);

/// A soft shadow, described as CSS does (box-shadow).
struct Shadow {
  float drop;     ///< How far it lies below its shape.
  float blur;     ///< The blur radius; it fades out this far from its edge.
  float spread;   ///< How much larger than its shape it is on every side.
  float opacity;  ///< The opacity of its black.
  /// \return How far it reaches beyond the sides of its shape.
  [[nodiscard]] float reach() const { return blur + spread; }
};

/// The shadow of a window with the focus.
inline constexpr Shadow active_shadow{
    .drop = 7, .blur = 13, .spread = 0, .opacity = 0.523F};
/// The shadow of a window without the focus.
inline constexpr Shadow inactive_shadow{
    .drop = 7, .blur = 14, .spread = 0, .opacity = 0.263F};
/// The shadow of a menu.
inline constexpr Shadow menu_shadow{
    .drop = 11, .blur = 16, .spread = 4, .opacity = 0.146F};
/// The shadow of a group.
inline constexpr Shadow group_shadow{
    .drop = 4, .blur = 8, .spread = -1, .opacity = 0.31F};
/// The shadow of a button, of one the mouse holds, and of a disabled one.
inline constexpr Shadow button_shadow{
    .drop = 2, .blur = 7.5F, .spread = -0.5F, .opacity = 0.207F};
inline constexpr Shadow held_shadow{
    .drop = 1, .blur = 1.5F, .spread = -0.5F, .opacity = 0.497F};
inline constexpr Shadow disabled_shadow{
    .drop = 1, .blur = 2, .spread = -1, .opacity = 0.21F};

/// Draws \a shadow of \a shape as rings of falling opacity, since the canvas
/// has no blur. It also lies under the edge of \a shape, which the caller
/// draws over it.
/// \param canvas The canvas to draw on.
/// \param shape The shape that throws the shadow.
/// \param shadow The shadow.
void draw_shadow(ngui::gfx::Canvas& canvas, const ngui::gfx::RRect& shape,
                 const Shadow& shadow);

}  // namespace enlightenmentlook::details
