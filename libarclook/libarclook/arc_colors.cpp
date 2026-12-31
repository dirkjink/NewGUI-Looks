// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libarclook/private/arc_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace arclook::details {

namespace gfx = ngui::gfx;

gfx::Color legible_on(const gfx::Color& wanted, const gfx::Color& ground) {
  // white has 3.1 on the theme's own blue
  constexpr float needed = 2.4F;
  if (contrast(wanted, ground) >= needed) {
    return wanted;
  }
  constexpr gfx::Color white = hex(0xFFFFFF);
  constexpr gfx::Color dark = hex(0x2F343F);
  return contrast(white, ground) > contrast(dark, ground) ? white : dark;
}

gfx::Color text_on(const gfx::Color& accent) {
  return legible_on(hex(0xFFFFFF), accent);
}

}  // namespace arclook::details
