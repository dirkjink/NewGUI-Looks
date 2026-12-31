// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmentalook/private/menta_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace mentalook::details {

namespace gfx = ngui::gfx;

gfx::Color text_on(const gfx::Color& accent) {
  if (accent == green) {
    return hex(0x3E473E);
  }
  constexpr gfx::Color dark = hex(0x2C2C2C);
  constexpr gfx::Color white = hex(0xFFFFFF);
  return contrast(accent, dark) >= contrast(accent, white) ? dark : white;
}

}  // namespace mentalook::details
