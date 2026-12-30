// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>

namespace mentalook::details {

using lookcommon::draw_shadow;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shadow;

/// Menta's green, the accent color unless the system has another one.
inline constexpr ngui::gfx::Color green = hex(0xACCD8A);

/// How a color of the theme follows from the accent: factors on its lightness
/// and its saturation (HSL).
struct Tone {
  float lightness;   ///< The factor on the lightness.
  float saturation;  ///< The factor on the saturation.
};

/// \param color An opaque color.
/// \param tone What to make of it.
/// \param lightest The lightness the result does not exceed, 0 to 1.
/// \return The color of the same hue.
[[nodiscard]] ngui::gfx::Color toned(const ngui::gfx::Color& color, Tone tone,
                                     float lightest = 1);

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

/// \param one An opaque color.
/// \param other Another one.
/// \return Their contrast as WCAG 2 defines it, 1 to 21.
[[nodiscard]] float contrast(const ngui::gfx::Color& one,
                             const ngui::gfx::Color& other);

/// \param accent An accent color.
/// \return The color of text on it: the theme's dark green, black or white on
/// another accent.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace mentalook::details
