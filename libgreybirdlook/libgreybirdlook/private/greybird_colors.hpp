// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

namespace greybirdlook::details {

using lookcommon::contrast;
using lookcommon::draw_shadow;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shade;
using lookcommon::Shadow;
using lookcommon::Tone;
using lookcommon::toned;

/// Greybird's blue, the accent color unless the system has another one.
inline constexpr Shade blue{.light = hex(0x398EE7), .dark = hex(0x145BA6)};

/// \param factor A factor.
/// \return The tone that has it for lightness and saturation alike.
[[nodiscard]] constexpr Tone both(float factor) {
  return {.lightness = factor, .saturation = factor};
}

/// A tone in Greybird's light and dark variant.
struct ToneShade {
  Tone light;  ///< In the light variant.
  Tone dark;   ///< In the dark variant.

  /// \param accent The accent.
  /// \param palette The palette drawn with.
  /// \return The tone of \a accent in the variant \a palette belongs to.
  [[nodiscard]] ngui::gfx::Color of(const ngui::gfx::Color& accent,
                                    const ngui::look::Palette& palette) const {
    return toned(accent, palette.is_dark() ? dark : light);
  }
};

/// \param tone A tone.
/// \return It in both variants.
[[nodiscard]] constexpr ToneShade in_both(Tone tone) {
  return {.light = tone, .dark = tone};
}

/// \param accent An accent color.
/// \return The color of text on it: the theme's white, but dark on an accent
/// too light for it.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace greybirdlook::details
