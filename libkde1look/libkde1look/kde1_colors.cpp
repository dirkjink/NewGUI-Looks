// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde1look/private/kde1_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace kde1look::details {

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

gfx::Color text_on(const gfx::Color& color) {
  return is_light(color) ? hex(0x000000) : hex(0xFFFFFF);
}

Shades shades_of(const gfx::Color& color) {
  constexpr float light = 1.5F;
  constexpr float midlight = 1.15F;
  constexpr float mid = 1.2F;
  constexpr float shade = 2;
  constexpr float half = 0.5F;
  Shades shades{.surface = color,
                .light = lighter(color, light),
                .midlight = lighter(color, midlight),
                .shade = darker(color, shade),
                .line = hex(0x000000)};
  shades.groove = mix(color, shades.light, half);
  if (is_light(color)) {
    shades.disabled = darker(color, mid);
    shades.emboss = shades.light;
  } else {
    // KDE takes the darker color here too, which nobody can read
    constexpr float readable = 0.35F;
    shades.disabled = mix(color, hex(0xFFFFFF), readable);
    shades.emboss = shades.shade;
  }
  return shades;
}

}  // namespace kde1look::details
