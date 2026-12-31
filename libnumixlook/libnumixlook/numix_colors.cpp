// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnumixlook/private/numix_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace numixlook::details {

namespace gfx = ngui::gfx;

gfx::Color legible_on(const gfx::Color& wanted, const gfx::Color& ground) {
  // white has 3.4 on the theme's own red
  constexpr float needed = 2.4F;
  if (contrast(wanted, ground) >= needed) {
    return wanted;
  }
  constexpr gfx::Color white = hex(0xFFFFFF);
  constexpr gfx::Color dark = hex(0x333333);
  return contrast(white, ground) > contrast(dark, ground) ? white : dark;
}

gfx::Color text_on(const gfx::Color& accent) {
  return legible_on(hex(0xFFFFFF), accent);
}

}  // namespace numixlook::details
