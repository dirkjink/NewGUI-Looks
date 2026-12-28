// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace athenalook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// The color of the title bars unless the system has an accent color: the
/// green blue of twm's own configuration.
inline constexpr ngui::gfx::Color own_accent = hex(0x22AA99);

/// \param from An opaque color.
/// \param to Another one.
/// \param share How much of \a to, 0 to 1.
/// \return The mixture: what one sees where the X server draws the two in
/// turns, pixel by pixel.
[[nodiscard]] ngui::gfx::Color mixed(const ngui::gfx::Color& from,
                                     const ngui::gfx::Color& to, float share);

/// \param color The color of a title bar.
/// \return The color of the title on it: twm's light gray, or black where that
/// could not be read.
[[nodiscard]] ngui::gfx::Color title_on(const ngui::gfx::Color& color);

}  // namespace athenalook::details
