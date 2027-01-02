// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

namespace jugendstillook::details {

namespace gfx = ngui::gfx;
using lookcommon::hex;
using lookcommon::mix;
using ngui::look::ColorRole;
using ngui::look::Palette;

inline constexpr auto pine = hex(0x114C3E);
inline constexpr auto ink = hex(0x123830);
inline constexpr auto ivory = hex(0xFFF6DC);
inline constexpr auto brass = hex(0xAD7127);
inline constexpr auto gold = hex(0xEDBF67);
inline constexpr auto poppy = hex(0xED4826);
inline constexpr auto leaf = hex(0x859C48);
inline constexpr auto night = hex(0x102623);

// Allow for rounding to 8-bit RGB when aiming for a text contrast of 4.5.
inline constexpr float label_contrast = 4.55F;

// For the fine rules and the outline of a resting control.
inline gfx::Color metal(const Palette& palette) {
  return palette.is_dark() ? gold : brass;
}

inline gfx::Color muted(const Palette& palette) {
  return mix(palette.get(ColorRole::panel_text),
             palette.get(ColorRole::panel_background), 0.38F);
}

}  // namespace jugendstillook::details
