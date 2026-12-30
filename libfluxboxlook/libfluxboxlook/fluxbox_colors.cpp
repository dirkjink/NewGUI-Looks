// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfluxboxlook/private/fluxbox_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace fluxboxlook::details {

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

gfx::Color lower_end(const gfx::Color& top) {
  constexpr float darker = 0.67F;
  return shade(top, darker);
}

Theme make_theme(const gfx::Color& paper) {
  if (is_light(paper)) {
    return {.dark = false,
            .paper = paper,
            .top = hex(0xEFEFEF),
            .bottom = hex(0xC6C3C6),
            .line = hex(0x000000),
            .ink = hex(0x000000),
            .field = hex(0xFFFFFF),
            .gray = hex(0x949694),
            .rule = hex(0x949694),
            .slot = hex(0xB8B6B8)};
  }
  return {.dark = true,
          .paper = paper,
          .top = hex(0x54565A),
          .bottom = hex(0x38393D),
          .line = hex(0x000000),
          .ink = hex(0xE6E7EC),
          .field = hex(0x242529),
          .gray = hex(0x8C8E92),
          .rule = hex(0x6A6C70),
          .slot = hex(0x2C2D31)};
}

}  // namespace fluxboxlook::details
