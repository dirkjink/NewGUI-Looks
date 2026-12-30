// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>

namespace motiflook::details {

using lookcommon::hex;

/// The color of the active window's frame and of the focus unless the system
/// has an accent color: CDE's orange.
inline constexpr ngui::gfx::Color own_accent = hex(0xEDA870);

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// The colors of a surface and its edges.
struct Shades {
  ngui::gfx::Color surface{};  ///< The surface.
  ngui::gfx::Color light{};    ///< Where light falls on its edges.
  ngui::gfx::Color dark{};     ///< The edges in the shade.
  ngui::gfx::Color select{};   ///< The surface when pressed, and grooves.
};

/// \param color An opaque color.
/// \return The shades Motif gives a surface of that color.
[[nodiscard]] Shades shades_of(const ngui::gfx::Color& color);

/// \param color An opaque color.
/// \return The color Motif gives text on it: black or white.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace motiflook::details
