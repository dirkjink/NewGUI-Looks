// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

namespace breezelook::details {

using lookcommon::draw_shadow;
using lookcommon::hex;
using lookcommon::over;
using lookcommon::Shade;
using lookcommon::Shadow;

/// Breeze's blue, the accent color unless the system has another one.
inline constexpr ngui::gfx::Color breeze_accent = hex(0x3DAEE9);

/// \param color An opaque color.
/// \param factor How much brighter to make it; every channel stays at most 1.
/// \return The brighter color.
[[nodiscard]] ngui::gfx::Color brighter(const ngui::gfx::Color& color,
                                        float factor);

/// A gray surface or line: the text color at a low opacity over what lies
/// below, as the theme computes its borders, grooves and checked buttons.
struct Ink {
  float amount;  ///< The opacity of the text color, 0 to 1.

  /// \param palette The palette drawn with.
  /// \return The opaque color on the window's background.
  [[nodiscard]] ngui::gfx::Color for_palette(
      const ngui::look::Palette& palette) const {
    return on(palette, ngui::look::ColorRole::panel_background);
  }

  /// \param palette The palette drawn with.
  /// \return The translucent color, for what lies over an unknown one.
  [[nodiscard]] ngui::gfx::Color translucent(
      const ngui::look::Palette& palette) const {
    return palette.get(ngui::look::ColorRole::panel_text).with_alpha(amount);
  }

  /// \param palette The palette drawn with.
  /// \param below The role of the color below.
  /// \return The opaque color on that background.
  [[nodiscard]] ngui::gfx::Color on(const ngui::look::Palette& palette,
                                    ngui::look::ColorRole below) const {
    return over(translucent(palette), palette.get(below));
  }
};

/// A colored surface or line: the accent at an opacity over what lies below.
struct Tint {
  float amount;  ///< The opacity of the accent, 0 to 1.

  /// \param palette The palette drawn with.
  /// \return The translucent accent.
  [[nodiscard]] ngui::gfx::Color translucent(
      const ngui::look::Palette& palette) const {
    return palette.get(ngui::look::ColorRole::control_highlight)
        .with_alpha(amount);
  }

  /// \param palette The palette drawn with.
  /// \param below The role of the color below.
  /// \return The opaque color on that background.
  [[nodiscard]] ngui::gfx::Color on(const ngui::look::Palette& palette,
                                    ngui::look::ColorRole below) const {
    return over(translucent(palette), palette.get(below));
  }
};

}  // namespace breezelook::details
