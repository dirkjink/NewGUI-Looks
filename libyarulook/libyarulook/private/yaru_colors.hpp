// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>

namespace yarulook::details {

using lookcommon::draw_shadow;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shade;
using lookcommon::Shadow;

/// Yaru's orange, the accent color unless the system has another one.
inline constexpr ngui::gfx::Color yaru_accent = hex(0xE95420);

/// How far a tone lies from the accent, as a difference in HSL lightness.
struct AccentTone {
  float light;  ///< In the light variant.
  float dark;   ///< In the dark variant.

  /// \param accent The accent color.
  /// \param is_dark true for the dark variant.
  /// \return The tone.
  [[nodiscard]] ngui::gfx::Color of(const ngui::gfx::Color& accent,
                                    bool is_dark) const;
};

// The tones Yaru derives from its orange (docs/yaru-measurements.md,
// "Accent"): the theme moves the lightness, hue and saturation stay.
inline constexpr AccentTone mark_tone{.light = 0.05F, .dark = 0};
inline constexpr AccentTone mark_hover_tone{.light = 0.12F, .dark = 0.07F};
inline constexpr AccentTone mark_pressed_tone{.light = -0.02F, .dark = -0.07F};
inline constexpr AccentTone thumb_pressed_tone{.light = -0.1F, .dark = 0.1F};
inline constexpr AccentTone slider_pressed_tone{.light = 0.1F, .dark = 0.1F};
inline constexpr AccentTone focus_tone{.light = 0.14F, .dark = 0.14F};
inline constexpr AccentTone link_tone{.light = -0.15F, .dark = 0.143F};

/// The opacity of the focus ring.
inline constexpr float focus_opacity = 0.7F;

/// \param color The color to change.
/// \param amount What to add to its HSL lightness, -1 to 1.
/// \return \a color with that lightness, its hue, saturation and opacity kept.
[[nodiscard]] ngui::gfx::Color shift_lightness(const ngui::gfx::Color& color,
                                               float amount);

}  // namespace yarulook::details
