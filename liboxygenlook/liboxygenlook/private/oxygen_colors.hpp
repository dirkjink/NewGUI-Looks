// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

namespace oxygenlook::details {

using lookcommon::contrast;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shade;
using lookcommon::Tone;
using lookcommon::toned;

/// The theme's accent color unless the system has another one: blue, in the
/// dark variant orange.
inline constexpr Shade own_accent{.light = hex(0x43ACE8),
                                  .dark = hex(0xF79F52)};

/// A color of the theme that belongs to its accent: with another accent, a tone
/// of that.
struct Tint {
  Shade own;   ///< With the theme's own accent.
  Tone light;  ///< What to make of another accent in the light variant.
  Tone dark;   ///< In the dark variant.

  /// \param accent The accent.
  /// \param palette The palette drawn with.
  /// \return The color in the variant \a palette belongs to.
  [[nodiscard]] ngui::gfx::Color of(const ngui::gfx::Color& accent,
                                    const ngui::look::Palette& palette) const {
    if (accent == own_accent.for_palette(palette)) {
      return own.for_palette(palette);
    }
    return toned(accent, palette.is_dark() ? dark : light);
  }
};

/// \param accent An accent color.
/// \param dark Whether it is for the dark variant.
/// \return The color of text on it: the theme's, white or dark by the variant,
/// or the other one where that could not be read.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent,
                                       bool dark);

}  // namespace oxygenlook::details
