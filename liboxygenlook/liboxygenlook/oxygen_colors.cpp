// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboxygenlook/private/oxygen_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace oxygenlook::details {

namespace gfx = ngui::gfx;

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const auto channel = [&color](float above, float below) {
    return (above * color.a) + (below * (1 - color.a));
  };
  return {channel(color.r, under.r), channel(color.g, under.g),
          channel(color.b, under.b), 1};
}

gfx::Color toned(const gfx::Color& color, Tone tone, float lightest) {
  // to HSL, whose hue stays implicit: the channels keep their order and their
  // distances' proportions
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

namespace {

// Relative luminance (WCAG 2).
float luminance(const gfx::Color& color) {
  const auto linear = [](float channel) {
    return channel <= 0.04045F ? channel / 12.92F
                               : std::pow((channel + 0.055F) / 1.055F, 2.4F);
  };
  return (0.2126F * linear(color.r)) + (0.7152F * linear(color.g)) +
         (0.0722F * linear(color.b));
}

}  // namespace

float contrast(const gfx::Color& one, const gfx::Color& other) {
  constexpr float flare = 0.05F;
  const float first = luminance(one) + flare;
  const float second = luminance(other) + flare;
  return std::max(first, second) / std::min(first, second);
}

gfx::Color text_on(const gfx::Color& accent, bool dark) {
  // white has 2.5 on the theme's own blue, its dark text 7.3 on the orange
  constexpr float needed = 2.4F;
  constexpr gfx::Color white = hex(0xFFFFFF);
  constexpr gfx::Color black = hex(0x262423);
  const gfx::Color& usual = dark ? black : white;
  const gfx::Color& other = dark ? white : black;
  return contrast(accent, usual) >= needed ? usual : other;
}

}  // namespace oxygenlook::details
