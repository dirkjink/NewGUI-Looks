// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace lookcommon {

namespace gfx = ngui::gfx;

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const auto channel = [&color](float above, float below) {
    return (above * color.a) + (below * (1 - color.a));
  };
  return {channel(color.r, under.r), channel(color.g, under.g),
          channel(color.b, under.b), 1};
}

gfx::Color mix(const gfx::Color& from, const gfx::Color& to, float part) {
  return {std::lerp(from.r, to.r, part), std::lerp(from.g, to.g, part),
          std::lerp(from.b, to.b, part), from.a};
}

float luminance(const gfx::Color& color) {
  const auto linear = [](float channel) {
    return channel <= 0.04045F ? channel / 12.92F
                               : std::pow((channel + 0.055F) / 1.055F, 2.4F);
  };
  return (0.2126F * linear(color.r)) + (0.7152F * linear(color.g)) +
         (0.0722F * linear(color.b));
}

float contrast(const gfx::Color& one, const gfx::Color& other) {
  constexpr float flare = 0.05F;
  const float first = luminance(one) + flare;
  const float second = luminance(other) + flare;
  return std::max(first, second) / std::min(first, second);
}

bool is_light(const gfx::Color& color, float middle) {
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b) > middle;
}

gfx::Color shade(const gfx::Color& color, float factor) {
  const float high = std::max({color.r, color.g, color.b});
  const float low = std::min({color.r, color.g, color.b});
  const float lightness = (high + low) / 2;
  const float range = high - low;
  const auto room = [](float at) { return 1 - std::fabs((2 * at) - 1); };
  const float target = std::clamp(lightness * factor, 0.0F, 1.0F);
  if (!(range > 0)) {
    return {target, target, target, color.a};
  }
  const float saturation =
      std::clamp(range / room(lightness) * factor, 0.0F, 1.0F);
  const float stretch = saturation * room(target) / range;
  const auto tone = [&](float channel) {
    return std::clamp(target + ((channel - lightness) * stretch), 0.0F, 1.0F);
  };
  return {tone(color.r), tone(color.g), tone(color.b), color.a};
}

gfx::Color toned(const gfx::Color& color, Tone tone, float lightest) {
  const float high = std::max({color.r, color.g, color.b});
  const float low = std::min({color.r, color.g, color.b});
  const float middle = (high + low) / 2;
  const float range = high - low;
  const float most = 1 - std::fabs((2 * middle) - 1);
  const float saturation = most > 0 ? range / most : 0;
  const float lightness =
      std::clamp(middle * tone.lightness, 0.0F, std::max(0.0F, lightest));
  const float wanted = std::clamp(saturation * tone.saturation, 0.0F, 1.0F) *
                       (1 - std::fabs((2 * lightness) - 1));
  const float scale = range > 0 ? wanted / range : 0;
  const auto channel = [&](float value) {
    return std::clamp(lightness + ((value - middle) * scale), 0.0F, 1.0F);
  };
  return {channel(color.r), channel(color.g), channel(color.b), color.a};
}

gfx::Color toned(const gfx::Color& color, float lightness, float lightest) {
  return toned(color, Tone{.lightness = lightness, .saturation = 1}, lightest);
}

}  // namespace lookcommon
