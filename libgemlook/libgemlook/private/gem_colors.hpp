// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace gemlook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// The two colors everything is drawn in, and what their patterns look like
/// from afar. GEM has no gray: it leaves out pixels.
struct Inks {
  ngui::gfx::Color paper{};  ///< The surface: white.
  ngui::gfx::Color ink{};    ///< Lines, text and what is chosen: black.
  ngui::gfx::Color gray{};   ///< Every other pixel: what is disabled.
  ngui::gfx::Color tint{};   ///< Every fourth pixel.
};

/// \param paper The color of the surface, opaque.
/// \param ink The color of the lines on it, opaque.
/// \return The two and what lies between them.
[[nodiscard]] Inks inks_from(const ngui::gfx::Color& paper,
                             const ngui::gfx::Color& ink);

/// \param color An opaque color.
/// \return The color of text on it: black or white.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace gemlook::details
