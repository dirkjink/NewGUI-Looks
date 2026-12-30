// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaftersteplook/private/afterstep_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace aftersteplook::details {

namespace gfx = ngui::gfx;

gfx::Color shade(const gfx::Color& color, float factor) {
  const auto tone = [factor](float channel) {
    return std::clamp(channel * factor, 0.0F, 1.0F);
  };
  return {tone(color.r), tone(color.g), tone(color.b), color.a};
}

gfx::Color mix(const gfx::Color& from, const gfx::Color& to, float part) {
  return {std::lerp(from.r, to.r, part), std::lerp(from.g, to.g, part),
          std::lerp(from.b, to.b, part), from.a};
}

bool is_light(const gfx::Color& color) {
  constexpr float middle = 0.5F;
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b) > middle;
}

gfx::Color text_on(const gfx::Color& accent) {
  return is_light(accent) ? hex(0x000000) : hex(0xF5F8FA);
}

gfx::Color mark_on(const Theme& theme, const gfx::Color& accent) {
  constexpr float lighter = 2;
  return theme.dark ? shade(accent, lighter) : accent;
}

Theme make_theme(const gfx::Color& paper) {
  if (is_light(paper)) {
    return {.dark = false,
            .paper = paper,
            .ink = hex(0x000000),
            .field = hex(0xFFFFFF),
            .gray = hex(0x868E96),
            .rule = hex(0x868E96)};
  }
  return {.dark = true,
          .paper = paper,
          .ink = bright,
          .field = hex(0x171C21),
          .gray = hex(0x868E96),
          .rule = blue};
}

}  // namespace aftersteplook::details
