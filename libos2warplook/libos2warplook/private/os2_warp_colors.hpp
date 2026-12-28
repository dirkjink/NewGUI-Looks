// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace os2warplook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// The color of the active window's title bar and of selected menu items unless
/// the system has an accent color.
inline constexpr ngui::gfx::Color own_accent = hex(0x2B00AA);

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// The colors of a surface, its edges and what is disabled on it.
struct Shades {
  ngui::gfx::Color surface{};   ///< The surface.
  ngui::gfx::Color light{};     ///< Where light falls on its edges.
  ngui::gfx::Color dark{};      ///< The edges in the shade.
  ngui::gfx::Color darkest{};   ///< The outer edges in the shade.
  ngui::gfx::Color groove{};    ///< Scroll bars, and buttons that are on.
  ngui::gfx::Color disabled{};  ///< Signs and text that are disabled.
};

/// \param color An opaque color.
/// \return The shades of a surface of that color.
[[nodiscard]] Shades shades_of(const ngui::gfx::Color& color);

/// \param shades The shades of a surface.
/// \return Those of a control on it that is disabled: OS/2 leaves out every
/// other pixel of it, which looks like the mean with the surface.
[[nodiscard]] Shades faded(const Shades& shades);

/// \param index The place of a tab.
/// \param surface The color of the page, which darkens the tabs of a dark one.
/// \return The color of the tab: OS/2 gives each its own, one after the other.
[[nodiscard]] ngui::gfx::Color tab_color(std::int32_t index,
                                         const ngui::gfx::Color& surface);

/// \param color An opaque color.
/// \return The color of text on it: black or white.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace os2warplook::details
