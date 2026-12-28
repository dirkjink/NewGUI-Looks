// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmetallook/private/metal_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace metallook::details {

namespace gfx = ngui::gfx;

namespace {

constexpr gfx::Color black = hex(0x333333);
constexpr gfx::Color white = hex(0xFFFFFF);

}  // namespace

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const float a = color.a;
  return {std::lerp(under.r, color.r, a), std::lerp(under.g, color.g, a),
          std::lerp(under.b, color.b, a), 1};
}

gfx::Color disabled_color(const Theme& theme) {
  constexpr float part = 0.455F;
  return over(theme.text.with_alpha(part), theme.panel);
}

gfx::Color face_start(const Theme& theme) {
  constexpr float part = 0.475F;
  return over(theme.shade.with_alpha(part), theme.light);
}

gfx::Color page_color(const Theme& theme) {
  constexpr float red = 16.0F / 255;
  constexpr float green = 14.0F / 255;
  constexpr float blue = 13.0F / 255;
  const gfx::Color& shade = theme.shade;
  return {std::min(shade.r + red, 1.0F), std::min(shade.g + green, 1.0F),
          std::min(shade.b + blue, 1.0F), 1};
}

gfx::Color text_on(const gfx::Color& color) {
  // what the eye sees; dark text stands out as well as white from this one
  constexpr float bright = 0.52F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? black : white;
}

}  // namespace metallook::details
