// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace riscoslook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// The color that fills sliders and progress bars unless the system has an
/// accent color.
inline constexpr ngui::gfx::Color own_accent = hex(0x777777);
/// The ball in a radio button that is on, and the edge of its color.
inline constexpr ngui::gfx::Color ball = hex(0x77DD77);
inline constexpr ngui::gfx::Color ball_edge = hex(0x44AA44);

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
  ngui::gfx::Color groove{};    ///< A button that is pressed.
  ngui::gfx::Color sunken{};    ///< A small box that is pressed or on.
  ngui::gfx::Color line{};      ///< The dark line around a group.
  ngui::gfx::Color disabled{};  ///< Signs and text that are disabled.
};

/// \param color An opaque color.
/// \return The shades of a surface of that color.
[[nodiscard]] Shades shades_of(const ngui::gfx::Color& color);

/// \param shades The shades of a surface.
/// \return Those of a control on it that is disabled: the mean of each color
/// and the light.
[[nodiscard]] Shades faded(const Shades& shades);

/// The colors of a piece of a window's frame, whose edges are two lines each.
struct Slab {
  ngui::gfx::Color face{};         ///< The surface.
  ngui::gfx::Color light{};        ///< The outer line above and at the left.
  ngui::gfx::Color inner_light{};  ///< The line inside it.
  ngui::gfx::Color inner_dark{};   ///< The inner line below and at the right.
  ngui::gfx::Color dark{};         ///< The line outside it.
  ngui::gfx::Color pressed{};      ///< The surface while it is pressed.
};

/// \param color The color of the frame, that of the palette.
/// \return The colors of its pieces.
[[nodiscard]] Slab slab_of(const ngui::gfx::Color& color);

/// \param color An opaque color.
/// \return The color of text on it: black or white.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace riscoslook::details
