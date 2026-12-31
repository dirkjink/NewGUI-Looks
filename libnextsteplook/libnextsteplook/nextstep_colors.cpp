// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnextsteplook/private/nextstep_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace nextsteplook::details {

namespace gfx = ngui::gfx;

namespace {

// How bright the eye sees a color, 0 to 1.
float brightness_of(const gfx::Color& color) {
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
}

gfx::Color scaled(const gfx::Color& color, float factor) {
  return {color.r * factor, color.g * factor, color.b * factor, color.a};
}

}  // namespace

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const float a = color.a;
  return {std::lerp(under.r, color.r, a), std::lerp(under.g, color.g, a),
          std::lerp(under.b, color.b, a), 1};
}

Shades shades_of(const gfx::Color& color) {
  // Two colors were measured (docs/looks/nextstep-look.md): the light gray has
  // white and half of itself, black has lighter grays on both sides. Other
  // colors lie between them, by their brightness.
  constexpr float gray = 2.0F / 3;
  const float part = std::min(brightness_of(color) / gray, 1.0F);
  constexpr float light_on_black = 0.714F;
  constexpr float dark_on_black = 0.38F;
  return {.surface = color,
          .light = over(white.with_alpha(std::lerp(light_on_black, 1.0F, part)),
                        color),
          .dark = over(white.with_alpha(std::lerp(dark_on_black, 0.0F, part)),
                       scaled(color, 0.5F))};
}

gfx::Color bar_color_of(const gfx::Color& accent) {
  constexpr float part = 2.0F / 3;
  return over(accent.with_alpha(part), white);
}

gfx::Color text_on(const gfx::Color& color) {
  constexpr float bright = 0.5F;
  return brightness_of(color) > bright ? black : white;
}

}  // namespace nextsteplook::details
