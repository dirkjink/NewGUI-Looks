// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde2look/private/kde2_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace kde2look::details {

namespace gfx = ngui::gfx;

gfx::Color lighter(const gfx::Color& color, float factor) {
  constexpr float steps = 255;
  const float high = std::max({color.r, color.g, color.b});
  const float low = std::min({color.r, color.g, color.b});
  if (!(high > 0)) {
    return color;
  }
  // a hair more, so that whole numbers stay what they are
  constexpr float hair = 0.01F;
  const float value = std::floor((high * factor * steps) + hair) / steps;
  const float range = high - low;
  const float saturation =
      std::max(0.0F, (range / high) - std::max(0.0F, value - 1));
  const float top = std::clamp(value, 0.0F, 1.0F);
  const auto tone = [&](float channel) {
    const float below = range > 0 ? (high - channel) / range : 0;
    return top * (1 - (saturation * below));
  };
  return {tone(color.r), tone(color.g), tone(color.b), color.a};
}

gfx::Color darker(const gfx::Color& color, float divisor) {
  return lighter(color, 1 / divisor);
}

gfx::Color mix(const gfx::Color& from, const gfx::Color& to, float part) {
  return {std::lerp(from.r, to.r, part), std::lerp(from.g, to.g, part),
          std::lerp(from.b, to.b, part), from.a};
}

bool is_light(const gfx::Color& color) {
  constexpr float middle = 0.6F;
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b) > middle;
}

Theme make_theme(const gfx::Color& paper, const gfx::Color& chosen) {
  constexpr float light = 1.28F;
  constexpr float step = 1.1F;
  constexpr float mid = 1.2F;
  constexpr float edge = 2.8F;
  const bool dark = !is_light(paper);
  return {.dark = dark,
          .paper = paper,
          .light = lighter(paper, light),
          .midlight = lighter(paper, step),
          .low = darker(paper, step),
          .mid = darker(paper, mid),
          .edge = darker(paper, edge),
          .ink = dark ? hex(0xE6E6E6) : hex(0x000000),
          // KDE takes mid in dark windows too, which nobody can read there
          .pale = dark ? hex(0x808080) : darker(paper, mid),
          .field = dark ? hex(0x262626) : hex(0xFFFFFF),
          .chosen = chosen,
          .chosen_text = is_light(chosen) ? hex(0x000000) : hex(0xFFFFFF)};
}

}  // namespace kde2look::details
