// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

namespace ukuilook::details {

using lookcommon::draw_shadow;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shade;
using lookcommon::Shadow;

/// UKUI's blue, the accent color unless the system has another one.
inline constexpr ngui::gfx::Color blue = hex(0x3790FA);

/// The theme gets most of its tones by laying black (in the light variant) or
/// white (in the dark one) over what is below, in these strengths.
inline constexpr float veil_hover_row = 0.05F;
inline constexpr float veil_disabled = 0.077F;
inline constexpr float veil_rest = 0.1F;
inline constexpr float veil_hover = 0.15F;
inline constexpr float veil_pressed = 0.2F;

/// \param color An opaque color.
/// \param palette The palette drawn with, which says the variant.
/// \param by The opacity of the black or white over it.
/// \return The color with the veil over it.
[[nodiscard]] ngui::gfx::Color veiled(const ngui::gfx::Color& color,
                                      const ngui::look::Palette& palette,
                                      float by);

/// \param one An opaque color.
/// \param other Another one.
/// \return Their contrast as WCAG 2 defines it, 1 to 21.
[[nodiscard]] float contrast(const ngui::gfx::Color& one,
                             const ngui::gfx::Color& other);

/// \param accent An accent color.
/// \return The color of text on it: the theme's white, but dark on an accent
/// too light for it.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

/// A shadow in UKUI's light and dark variant.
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

/// The shadow of a window with the focus.
inline constexpr ShadowShade active_shadow{
    .light = {.drop = 22, .blur = 34, .spread = 0, .opacity = 0.315F},
    .dark = {.drop = 30, .blur = 86, .spread = -1, .opacity = 0.415F}};
/// The shadow of a window without the focus.
inline constexpr ShadowShade inactive_shadow{
    .light = {.drop = 15, .blur = 22, .spread = 0, .opacity = 0.214F},
    .dark = {.drop = 25, .blur = 70, .spread = 6, .opacity = 0.252F}};

}  // namespace ukuilook::details
