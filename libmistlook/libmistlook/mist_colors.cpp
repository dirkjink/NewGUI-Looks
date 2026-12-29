// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmistlook/private/mist_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace mistlook::details {

namespace gfx = ngui::gfx;

gfx::Color shade(const gfx::Color& color, float factor) {
  const float high = std::max({color.r, color.g, color.b});
  const float low = std::min({color.r, color.g, color.b});
  const float lightness = (high + low) / 2;
  const float range = high - low;
  // the widest range of the channels a lightness has room for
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

gfx::Color mix(const gfx::Color& from, const gfx::Color& to, float part) {
  return {std::lerp(from.r, to.r, part), std::lerp(from.g, to.g, part),
          std::lerp(from.b, to.b, part), from.a};
}

bool is_light(const gfx::Color& color) {
  constexpr float middle = 0.6F;
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b) > middle;
}

Surface surface_of(const gfx::Color& face) {
  constexpr float lighter = 1.3F;
  constexpr float darker = 0.7F;
  return {
      .face = face, .light = shade(face, lighter), .dark = shade(face, darker)};
}

Theme make_theme(const gfx::Color& paper, const gfx::Color& chosen) {
  const bool dark = !is_light(paper);
  return {.dark = dark,
          .paper = paper,
          .ink = dark ? hex(0xE6E6E6) : hex(0x000000),
          .hover = dark ? hex(0x484848) : hex(0xF6F6F6),
          .pressed = dark ? hex(0x303030) : hex(0xCDCDCD),
          .field = dark ? hex(0x262626) : hex(0xFFFFFF),
          .off = dark ? hex(0x363636) : hex(0xDDDDDD),
          .gray = hex(0x888888),
          .chosen = chosen,
          .chosen_text = is_light(chosen) ? hex(0x000000) : hex(0xFFFFFF)};
}

}  // namespace mistlook::details
