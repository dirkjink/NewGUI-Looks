// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>

namespace openlooklook::details {

using lookcommon::hex;

/// The color that fills sliders and gauges unless the system has an accent
/// color.
inline constexpr ngui::gfx::Color own_accent = hex(0x000000);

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
  ngui::gfx::Color groove{};    ///< What is pressed, chosen or sunken.
  ngui::gfx::Color disabled{};  ///< Signs and text that are disabled.
  ngui::gfx::Color sign{};      ///< The arrows of scroll bars.
  ngui::gfx::Color carving{};   ///< The inside of carved triangles.
};

/// \param color An opaque color.
/// \return The shades of a surface of that color.
[[nodiscard]] Shades shades_of(const ngui::gfx::Color& color);

/// \param shades The shades of a surface.
/// \return Those of a control on it that is disabled: OPEN LOOK leaves out
/// every other pixel of it, which looks like the mean with the surface.
[[nodiscard]] Shades faded(const Shades& shades);

/// \param color An opaque color.
/// \return The color of text on it: black or white.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace openlooklook::details
