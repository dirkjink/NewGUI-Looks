// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenboxlook/private/openbox_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace openboxlook::details {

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
  constexpr float darker = 0.73F;
  return shade(top, darker);
}

Theme make_theme(const gfx::Color& paper) {
  if (is_light(paper)) {
    return {.dark = false,
            .paper = paper,
            .panel = hex(0xE6E6E6),
            .high = hex(0xFFFFFF),
            .low = hex(0xACACAC),
            .top = hex(0xE1E1E1),
            .bottom = hex(0xA5A2A5),
            .slot = hex(0xCDCAC7),
            .line = hex(0x222222),
            .ink = hex(0x000000),
            .field = hex(0xFFFFFF),
            .gray = hex(0x737573),
            .rule = hex(0xA5A2A5)};
  }
  return {.dark = true,
          .paper = paper,
          .panel = hex(0x3C3D45),
          .high = hex(0x5E5F69),
          .low = hex(0x292A30),
          .top = hex(0x56575F),
          .bottom = hex(0x36373E),
          .slot = hex(0x26272C),
          .line = hex(0x101014),
          .ink = hex(0xE8E8EE),
          .field = hex(0x1F2025),
          .gray = hex(0x92939B),
          .rule = hex(0x5E5F69)};
}

}  // namespace openboxlook::details
