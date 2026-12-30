// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnumixlook/private/numix_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace numixlook::details {

namespace gfx = ngui::gfx;

gfx::Color toned(const gfx::Color& color, float lightness, float lightest) {
  // to HSL, whose hue stays implicit: the channels keep their order and their
  // distances' proportions
  const float high = std::max({color.r, color.g, color.b});
  const float low = std::min({color.r, color.g, color.b});
  const float middle = (high + low) / 2;
  const float range = high - low;
  const float most = 1 - std::fabs((2 * middle) - 1);
  const float saturation = most > 0 ? range / most : 0;

  const float target =
      std::clamp(middle * lightness, 0.0F, std::max(0.0F, lightest));
  const float wanted = saturation * (1 - std::fabs((2 * target) - 1));
  const float scale = range > 0 ? wanted / range : 0;
  const auto channel = [&](float value) {
    return std::clamp(target + ((value - middle) * scale), 0.0F, 1.0F);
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

gfx::Color legible_on(const gfx::Color& wanted, const gfx::Color& ground) {
  // white has 3.4 on the theme's own red
  constexpr float needed = 2.4F;
  if (contrast(wanted, ground) >= needed) {
    return wanted;
  }
  constexpr gfx::Color white = hex(0xFFFFFF);
  constexpr gfx::Color dark = hex(0x333333);
  return contrast(white, ground) > contrast(dark, ground) ? white : dark;
}

gfx::Color text_on(const gfx::Color& accent) {
  return legible_on(hex(0xFFFFFF), accent);
}

}  // namespace numixlook::details
