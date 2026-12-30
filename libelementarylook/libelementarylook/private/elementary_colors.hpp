// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

namespace elementarylook::details {

using lookcommon::draw_shadow;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shade;
using lookcommon::Shadow;

/// elementary's blueberry, the accent color unless the system has another one.
inline constexpr Shade blueberry{.light = hex(0x58AEF9), .dark = hex(0x50A3F3)};

/// \param color An opaque color.
/// \param factor What to multiply its channels with, 0 to 1.
/// \return The darker color.
[[nodiscard]] constexpr ngui::gfx::Color darker(const ngui::gfx::Color& color,
                                                float factor) {
  return {color.r * factor, color.g * factor, color.b * factor, color.a};
}

/// A shadow in elementary's light and dark variant.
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

}  // namespace elementarylook::details
