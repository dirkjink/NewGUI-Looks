// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenmentlook/private/enlightenment_colors.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <cmath>

namespace enlightenmentlook::details {

namespace gfx = ngui::gfx;
using ngui::look::Palette;

gfx::Color text_on(const Palette& palette, const gfx::Color& accent) {
  // the theme's own pairs have 2.7 and 2.9
  constexpr float needed = 2.3F;
  const gfx::Color strong = strong_text.for_palette(palette);
  return contrast(accent, strong) >= needed ? strong : hex(0x202020);
}

}  // namespace enlightenmentlook::details
