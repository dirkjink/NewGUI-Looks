// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>

namespace numixlook::details {

using lookcommon::contrast;
using lookcommon::draw_shadow;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shade;
using lookcommon::Shadow;
using lookcommon::toned;

/// Numix's red, the accent color unless the system has another one, the same in
/// both variants.
inline constexpr ngui::gfx::Color red = hex(0xF0544C);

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

}  // namespace numixlook::details
