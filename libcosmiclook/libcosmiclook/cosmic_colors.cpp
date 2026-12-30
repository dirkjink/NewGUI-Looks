// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcosmiclook/private/cosmic_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace cosmiclook::details {

namespace gfx = ngui::gfx;

namespace {

// Relative luminance (WCAG 2).
float luminance(const gfx::Color& color) {
  const auto linear = [](float channel) {
    return channel <= 0.04045F ? channel / 12.92F
                               : std::pow((channel + 0.055F) / 1.055F, 2.4F);
  };
  return (0.2126F * linear(color.r)) + (0.7152F * linear(color.g)) +
         (0.0722F * linear(color.b));
}

}  // namespace

float contrast(const gfx::Color& one, const gfx::Color& other) {
  constexpr float flare = 0.05F;
  const float first = luminance(one) + flare;
  const float second = luminance(other) + flare;
  return std::max(first, second) / std::min(first, second);
}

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
