// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenment16look/private/enlightenment16_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace enlightenment16look::details {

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

gfx::Color text_on(const gfx::Color& color) {
  constexpr float middle = 0.6F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > middle ? hex(0x464646) : hex(0xFFFFFF);
}

Theme make_theme(const gfx::Color& paper) {
  if (is_light(paper)) {
    return {.dark = false,
            .paper = paper,
            .top = hex(0xF4F4F4),
            .bottom = hex(0xD7D6D6),
            .idle_top = hex(0xECEDEC),
            .idle_bottom = hex(0xC7C7C7),
            .item_top = hex(0xF5F5F5),
            .item_bottom = hex(0xC1C1C1),
            .bar = hex(0xEFEFEF),
            .line = hex(0x525252),
            .edge = hex(0x000000),
            .ink = hex(0x464646),
            .sign = hex(0x6C6C6C),
            .field = hex(0xFFFFFF),
            .gray = hex(0x9C9B9A),
            .rule = hex(0xB9B8B7),
            .soft_rule = hex(0xD6D5D3)};
  }
  return {.dark = true,
          .paper = paper,
          .top = hex(0x5A5C60),
          .bottom = hex(0x43454A),
          .idle_top = hex(0x505256),
          .idle_bottom = hex(0x3A3C40),
          .item_top = hex(0x6A6C71),
          .item_bottom = hex(0x4C4E53),
          .bar = hex(0x4A4C50),
          .line = hex(0x17181A),
          .edge = hex(0x000000),
          .ink = hex(0xE2E3E5),
          .sign = hex(0xD0D1D4),
          .field = hex(0x2B2C2F),
          .gray = hex(0x8E9095),
          .rule = hex(0x222326),
          .soft_rule = hex(0x5A5C60)};
}

}  // namespace enlightenment16look::details
