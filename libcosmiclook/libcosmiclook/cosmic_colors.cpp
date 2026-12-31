// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcosmiclook/private/cosmic_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace cosmiclook::details {

namespace gfx = ngui::gfx;

gfx::Color readable_accent(const gfx::Color& accent, bool dark) {
  // where the theme gives up an accent, and what it makes of it then, was
  // measured with nine accents
  constexpr float light_needed = 3;
  constexpr float dark_needed = 5;
  constexpr float dark_wanted = 8.5F;
  if (!dark) {
    return contrast(accent, window_shade.light) < light_needed ? hex(0x000000)
                                                               : accent;
  }
  if (contrast(accent, window_shade.dark) >= dark_needed) {
    return accent;
  }
  constexpr int steps = 100;
  gfx::Color paler = accent;
  for (int step = 1; step <= steps; step++) {
    const float white = static_cast<float>(step) / steps;
    paler = over(hex(0xFFFFFF, white), accent);
    if (contrast(paler, window_shade.dark) >= dark_wanted) {
      break;
    }
  }
  return paler;
}

}  // namespace cosmiclook::details
