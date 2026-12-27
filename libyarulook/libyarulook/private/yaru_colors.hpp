// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/palette.hpp>

#include <cstdint>

namespace yarulook::details {

/// A color in Yaru's light and dark variant.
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

/// Yaru's orange, the accent color unless the system has another one.
inline constexpr ngui::gfx::Color yaru_accent = hex(0xE95420);

/// How far a tone lies from the accent, as a difference in HSL lightness.
struct AccentTone {
  float light;  ///< In the light variant.
  float dark;   ///< In the dark variant.

  /// \param accent The accent color.
  /// \param is_dark true for the dark variant.
  /// \return The tone.
  [[nodiscard]] ngui::gfx::Color of(const ngui::gfx::Color& accent,
                                    bool is_dark) const;
};

// The tones Yaru derives from its orange (docs/yaru-measurements.md,
// "Accent"): the theme moves the lightness, hue and saturation stay.
inline constexpr AccentTone mark_tone{.light = 0.05F, .dark = 0};
inline constexpr AccentTone mark_hover_tone{.light = 0.12F, .dark = 0.07F};
inline constexpr AccentTone mark_pressed_tone{.light = -0.02F, .dark = -0.07F};
inline constexpr AccentTone thumb_pressed_tone{.light = -0.1F, .dark = 0.1F};
inline constexpr AccentTone slider_pressed_tone{.light = 0.1F, .dark = 0.1F};
inline constexpr AccentTone focus_tone{.light = 0.14F, .dark = 0.14F};
inline constexpr AccentTone link_tone{.light = -0.15F, .dark = 0.143F};

/// The opacity of the focus ring.
inline constexpr float focus_opacity = 0.7F;

/// \param color The color to change.
/// \param amount What to add to its HSL lightness, -1 to 1.
/// \return \a color with that lightness, its hue, saturation and opacity kept.
[[nodiscard]] ngui::gfx::Color shift_lightness(const ngui::gfx::Color& color,
                                               float amount);

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// A shadow as CSS describes it (box-shadow).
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

}  // namespace yarulook::details
