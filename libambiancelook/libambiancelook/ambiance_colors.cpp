// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libambiancelook/private/ambiance_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace ambiancelook::details {

namespace gfx = ngui::gfx;

gfx::Color text_on(const gfx::Color& accent) {
  if (accent == orange) {
    // it has 2.8 on the orange, less than the dark text would
    return hex(0xFFFFFF);
  }
  constexpr gfx::Color dark = hex(0x3C3C3C);
  constexpr gfx::Color white = hex(0xFFFFFF);
  return contrast(accent, dark) >= contrast(accent, white) ? dark : white;
}

}  // namespace ambiancelook::details
