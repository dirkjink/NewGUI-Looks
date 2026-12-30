// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>

namespace ctwmlook::details {

using lookcommon::hex;

/// The color of the active window's edge unless the system has an accent color,
/// and that of the other windows.
inline constexpr ngui::gfx::Color own_accent = hex(0xB22222);
inline constexpr ngui::gfx::Color inactive_edge = hex(0x4682B4);
/// The title bar of every window.
inline constexpr ngui::gfx::Color title_surface = hex(0xE6E6FA);
inline constexpr ngui::gfx::Color title_text = hex(0x000000);

/// The colors of a raised part.
struct Shades {
  ngui::gfx::Color light{};  ///< The lines above and at the left.
  ngui::gfx::Color dark{};   ///< Those below and at the right.
};

/// \param surface The color of a part.
/// \return The light and dark lines ctwm draws for it: two fifths of the way to
/// white, and two fifths of the color.
[[nodiscard]] Shades shades_of(const ngui::gfx::Color& surface);

}  // namespace ctwmlook::details
