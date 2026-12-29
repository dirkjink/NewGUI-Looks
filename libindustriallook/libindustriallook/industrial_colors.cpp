// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libindustriallook/private/industrial_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace industriallook::details {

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

gfx::Color tone(const gfx::Color& surface, float part) {
  constexpr float darkest = 0.4F;
  const float seen =
      (0.3F * surface.r) + (0.59F * surface.g) + (0.11F * surface.b);
  return mix(surface, seen < darkest ? hex(0xFFFFFF) : hex(0x000000), part);
}

Theme make_theme(const gfx::Color& paper, const gfx::Color& chosen) {
  const bool dark = !is_light(paper);
  return {.dark = dark,
          .paper = paper,
          .ink = dark ? hex(0xE6E6E6) : hex(0x000000),
          .hover = dark ? hex(0x4A4E51) : hex(0xFFFFFF),
          .pressed = dark ? hex(0x303335) : hex(0xD9D9D9),
          .off = dark ? hex(0x303335) : hex(0xD9D9D9),
          .field = dark ? hex(0x2B2B2B) : hex(0xFFFFFF),
          .field_off = dark ? hex(0x303335) : hex(0xEEEBE7),
          .gray = dark ? hex(0x8C8C8C) : hex(0x757575),
          .chosen = chosen,
          .chosen_text = is_light(chosen) ? hex(0x000000) : hex(0xFFFFFF)};
}

Caption caption_of(const Theme& theme, bool focus) {
  const gfx::Color white = hex(0xFFFFFF);
  const gfx::Color black = hex(0x000000);
  if (!focus) {
    const gfx::Color sign = tone(theme.paper, 0.235F);
    return {.top = theme.paper,
            .bottom = theme.paper,
            .light = shade(theme.paper, 2),
            .dark = shade(theme.paper, 0.7F),
            .side_top = theme.paper,
            .side = theme.paper,
            .rim = tone(theme.paper, 0.16F),
            .face = black.with_alpha(0),
            .hover = white.with_alpha(theme.dark ? 0.1F : 0.6F),
            .held = black.with_alpha(0.1F),
            .sign = sign,
            .held_sign = sign};
  }
  // the border gets as much lighter below as windows are
  const gfx::Color dark = shade(theme.chosen, 0.7F);
  const float lift = theme.dark ? 0.02F : 0.38F;
  const auto lifted = [lift](float channel) {
    return std::min(channel + lift, 1.0F);
  };
  return {.top = shade(theme.chosen, 1.1F),
          .bottom = shade(theme.chosen, 0.77F),
          .light = shade(theme.chosen, 1.56F),
          .dark = dark,
          .side_top = dark,
          .side = {lifted(dark.r), lifted(dark.g), lifted(dark.b), dark.a},
          .rim = white.with_alpha(0.26F),
          .face = black.with_alpha(0.275F),
          .hover = hex(theme.dark ? 0x242424 : 0x737373, 0.48F),
          .held = hex(theme.dark ? 0x0B0B0B : 0x1A1A1A, 0.75F),
          .sign = white,
          .held_sign = hex(0xBCBCBC)};
}

}  // namespace industriallook::details
