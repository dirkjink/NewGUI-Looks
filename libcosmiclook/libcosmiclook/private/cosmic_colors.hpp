// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

namespace cosmiclook::details {

using lookcommon::draw_shadow;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shade;
using lookcommon::Shadow;

/// COSMIC's accent color unless the system has another one.
inline constexpr Shade default_accent{.light = hex(0x00525A),
                                      .dark = hex(0x63D0DF)};
/// The color of windows, on which COSMIC's translucent colors were measured.
inline constexpr Shade window_shade{.light = hex(0xD7D7D7),
                                    .dark = hex(0x1B1B1B)};

/// \param one An opaque color.
/// \param other Another one.
/// \return The contrast between them as WCAG 2 defines it, 1 to 21.
[[nodiscard]] float contrast(const ngui::gfx::Color& one,
                             const ngui::gfx::Color& other);

/// \param accent An accent color.
/// \param dark true for the dark variant.
/// \return The color of text in the accent: the accent itself, but where it is
/// too close to the window black in the light and a paler tone in the dark
/// variant.
[[nodiscard]] ngui::gfx::Color readable_accent(const ngui::gfx::Color& accent,
                                               bool dark);

/// A shadow in COSMIC's light and dark variant.
struct ShadowShade {
  Shadow light;  ///< In the light variant.
  Shadow dark;   ///< In the dark variant.

  /// \param palette The palette drawn with.
  /// \return The shadow of the variant \a palette belongs to.
  [[nodiscard]] const Shadow& for_palette(
      const ngui::look::Palette& palette) const {
    return palette.is_dark() ? dark : light;
  }
};

}  // namespace cosmiclook::details
