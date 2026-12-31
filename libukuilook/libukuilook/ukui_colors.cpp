// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libukuilook/private/ukui_colors.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <cmath>

namespace ukuilook::details {

namespace gfx = ngui::gfx;
using ngui::look::Palette;

gfx::Color veiled(const gfx::Color& color, const Palette& palette, float by) {
  return over(hex(palette.is_dark() ? 0xFFFFFF : 0x000000, by), color);
}

gfx::Color text_on(const gfx::Color& accent) {
  // white has 3.2 on the theme's own blue
  constexpr float needed = 2.4F;
  constexpr gfx::Color white = hex(0xFFFFFF);
  return contrast(accent, white) >= needed ? white : hex(0x212121);
}

}  // namespace ukuilook::details
