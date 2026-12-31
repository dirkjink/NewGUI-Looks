// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>

namespace mentalook::details {

using lookcommon::contrast;
using lookcommon::draw_shadow;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shadow;
using lookcommon::Tone;
using lookcommon::toned;

/// Menta's green, the accent color unless the system has another one.
inline constexpr ngui::gfx::Color green = hex(0xACCD8A);

/// A color of the theme that belongs to its green: with another accent, a tone
/// of that.
struct Tint {
  ngui::gfx::Color own;  ///< With the theme's green.
  Tone tone;             ///< What to make of another accent.

  /// \param accent The accent.
  /// \return The color.
  [[nodiscard]] ngui::gfx::Color of(const ngui::gfx::Color& accent) const {
    return accent == green ? own : toned(accent, tone);
  }
};

/// \param accent An accent color.
/// \return The color of text on it: the theme's dark green, black or white on
/// another accent.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace mentalook::details
