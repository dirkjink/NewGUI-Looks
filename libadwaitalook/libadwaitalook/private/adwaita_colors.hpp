// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/palette.hpp>

#include <cstdint>

namespace adwaitalook::details {

/// A color in Adwaita's light and dark variant.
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

/// Adwaita's blue, the accent color unless the system has another one.
inline constexpr ngui::gfx::Color adwaita_accent = hex(0x3584E4);

/// The opacity of the focus ring.
inline constexpr float focus_opacity = 0.5F;

/// \param accent The accent color.
/// \param is_dark true for the dark variant.
/// \return The tone of \a accent that can be read on a window: links and the
/// focus ring. Its lightness in the color space OKLab is at most 0.5 in the
/// light variant and at least 0.85 in the dark one.
[[nodiscard]] ngui::gfx::Color standalone_accent(const ngui::gfx::Color& accent,
                                                 bool is_dark);

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// A gray surface or line: the text color at a low opacity over what lies
/// below, as the theme defines nearly all of them.
struct Ink {
  float amount;  ///< The opacity of the text color, 0 to 1.

  /// \param palette The palette drawn with.
  /// \return The opaque color on the window's background.
  [[nodiscard]] ngui::gfx::Color for_palette(
      const ngui::look::Palette& palette) const {
    return on(palette, ngui::look::ColorRole::panel_background);
  }

  /// \param palette The palette drawn with.
  /// \return The translucent color, for what lies over an unknown one.
  [[nodiscard]] ngui::gfx::Color translucent(
      const ngui::look::Palette& palette) const {
    return palette.get(ngui::look::ColorRole::panel_text).with_alpha(amount);
  }

  /// \param palette The palette drawn with.
  /// \param below The role of the color below.
  /// \return The opaque color on that background.
  [[nodiscard]] ngui::gfx::Color on(const ngui::look::Palette& palette,
                                    ngui::look::ColorRole below) const {
    return over(translucent(palette), palette.get(below));
  }
};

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

}  // namespace adwaitalook::details
