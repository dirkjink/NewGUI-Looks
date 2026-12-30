// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowmakerlook/private/windowmaker_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace windowmakerlook::details {

namespace gfx = ngui::gfx;

gfx::Color shift(const gfx::Color& color, float amount) {
  const auto tone = [amount](float channel) {
    return std::clamp(channel + amount, 0.0F, 1.0F);
  };
  return {tone(color.r), tone(color.g), tone(color.b), color.a};
}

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

Theme make_theme(const gfx::Color& paper) {
  constexpr float half = 0.5F;
  if (is_light(paper)) {
    const gfx::Color shadow = hex(0x515551);
    return {.dark = false,
            .paper = paper,
            .light = hex(0xFFFFFF),
            .shadow = shadow,
            .ink = hex(0x000000),
            .field = hex(0xFFFFFF),
            .gray = shadow,
            .groove = mix(paper, shadow, half),
            .tab = hex(0x848484),
            .tab_light = hex(0xD9D9D9),
            .chosen = hex(0xFFFFFF),
            .chosen_text = hex(0x000000)};
  }
  const gfx::Color shadow = hex(0x1E1F1E);
  return {.dark = true,
          .paper = paper,
          .light = hex(0x6E6C6E),
          .shadow = shadow,
          .ink = hex(0xE8E8E8),
          .field = hex(0x242324),
          .gray = hex(0x8E908E),
          .groove = mix(paper, shadow, half),
          .tab = hex(0x2C2B2C),
          .tab_light = hex(0x545254),
          .chosen = hex(0x6E6C6E),
          .chosen_text = hex(0xFFFFFF)};
}

}  // namespace windowmakerlook::details
