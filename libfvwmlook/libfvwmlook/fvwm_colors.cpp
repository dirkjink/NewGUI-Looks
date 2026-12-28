// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfvwmlook/private/fvwm_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace fvwmlook::details {

namespace gfx = ngui::gfx;

namespace {

// How much color there can be at \a lightness: none in black and white.
float most_chroma(float lightness) {
  return 1 - std::fabs((2 * lightness) - 1);
}

// \a color with its lightness and saturation (HLS) times \a factor, both at
// most 1; the hue stays.
gfx::Color scaled(const gfx::Color& color, float factor) {
  const float most = std::max({color.r, color.g, color.b});
  const float least = std::min({color.r, color.g, color.b});
  const float chroma = most - least;
  const float lightness = (most + least) / 2;
  const float target = std::clamp(lightness * factor, 0.0F, 1.0F);
  float share = 0;  // of the distance from gray that stays
  if (chroma > 0) {
    const float saturation =
        std::min(1.0F, chroma / most_chroma(lightness) * factor);
    share = saturation * most_chroma(target) / chroma;
  }
  const auto channel = [&](float value) {
    return std::clamp(target + ((value - lightness) * share), 0.0F, 1.0F);
  };
  return {channel(color.r), channel(color.g), channel(color.b), 1};
}

}  // namespace

Shades shades_of(const gfx::Color& surface) {
  constexpr float lighter = 1.4F;
  constexpr float darker = 0.5F;
  return {.surface = surface,
          .light = scaled(surface, lighter),
          .dark = scaled(surface, darker)};
}

gfx::Color title_on(const gfx::Color& surface) {
  // OpenBSD's gray has a brightness of 0.75
  constexpr float bright = 0.45F;
  const float seen =
      (0.3F * surface.r) + (0.59F * surface.g) + (0.11F * surface.b);
  return seen > bright ? hex(0x000000) : hex(0xBEBEBE);
}

}  // namespace fvwmlook::details
