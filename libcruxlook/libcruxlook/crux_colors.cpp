// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcruxlook/private/crux_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cruxlook::details {

namespace gfx = ngui::gfx;

gfx::Color mix(const gfx::Color& from, const gfx::Color& to, float part) {
  return {std::lerp(from.r, to.r, part), std::lerp(from.g, to.g, part),
          std::lerp(from.b, to.b, part), from.a};
}

gfx::Color tone(const gfx::Color& color, float step) {
  const float at = std::clamp(step, 0.0F, 2.0F);
  return at <= 1 ? mix(hex(0x000000, color.a), color, at)
                 : mix(color, hex(0xFFFFFF), at - 1);
}

bool is_light(const gfx::Color& color) {
  constexpr float middle = 0.6F;
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b) > middle;
}

gfx::Color metal(const Theme& theme, std::uint8_t measured) {
  constexpr float base = measured_paper;
  constexpr float white = 255;
  constexpr float on_dark = 0.2F;
  const float gray = measured;
  if (gray <= base) {
    return tone(theme.paper, gray / base);
  }
  const float light = (gray - base) / (white - base);
  return tone(theme.paper, 1 + (theme.dark ? light * on_dark : light));
}

gfx::Color shadow(float strength) { return hex(0x000000, strength); }

Theme make_theme(const gfx::Color& paper, const gfx::Color& accent) {
  const bool dark = !is_light(paper);
  return {.dark = dark,
          .paper = paper,
          .ink = dark ? hex(0xE6E6E6) : hex(0x000000),
          .field = dark ? hex(0x262626) : hex(0xFFFFFF),
          .gray = dark ? hex(0x8C8C8C) : hex(0x555555),
          .accent = accent};
}

}  // namespace cruxlook::details
