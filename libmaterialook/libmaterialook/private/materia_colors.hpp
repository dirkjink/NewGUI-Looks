// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>

namespace materialook::details {

using lookcommon::contrast;
using lookcommon::draw_shadow;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shade;
using lookcommon::Shadow;
using lookcommon::toned;

/// Materia's blue in the light variant, the accent color unless the system has
/// another one.
inline constexpr ngui::gfx::Color blue = hex(0x1967D2);
/// The paler one the dark variant has.
inline constexpr ngui::gfx::Color pale_blue = hex(0x8AB4F8);

/// The opacity of the accent on what is selected.
inline constexpr float selection_opacity = 0.24F;

/// \param wanted The color the theme writes and draws in.
/// \param ground The opaque color below it.
/// \return \a wanted, but white or dark on a ground on which it could not be
/// read.
[[nodiscard]] ngui::gfx::Color legible_on(const ngui::gfx::Color& wanted,
                                          const ngui::gfx::Color& ground);

/// \param accent An accent color.
/// \return The color of text on it: the theme's white, but dark on an accent
/// too light for it.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace materialook::details
