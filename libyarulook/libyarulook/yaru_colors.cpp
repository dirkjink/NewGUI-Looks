// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libyarulook/private/yaru_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace yarulook::details {

namespace gfx = ngui::gfx;

gfx::Color shift_lightness(const gfx::Color& color, float amount) {
  const float high = std::max({color.r, color.g, color.b});
  const float low = std::min({color.r, color.g, color.b});
  const float lightness = (high + low) / 2;
  const float wanted = std::clamp(lightness + amount, 0.0F, 1.0F);
  // With hue and saturation kept, every channel's distance from the
  // lightness grows or shrinks with the room HSL leaves at that lightness.
  const float room = 1 - std::fabs((2 * lightness) - 1);
  const float wanted_room = 1 - std::fabs((2 * wanted) - 1);
  const float factor = room > 0 ? wanted_room / room : 0;
  const auto channel = [&](float value) {
    return std::clamp(wanted + ((value - lightness) * factor), 0.0F, 1.0F);
  };
  return {channel(color.r), channel(color.g), channel(color.b), color.a};
}

gfx::Color AccentTone::of(const gfx::Color& accent, bool is_dark) const {
  return shift_lightness(accent, is_dark ? dark : light);
}

}  // namespace yarulook::details
