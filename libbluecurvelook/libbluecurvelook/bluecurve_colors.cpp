// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbluecurvelook/private/bluecurve_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace bluecurvelook::details {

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

Theme make_theme(const gfx::Color& paper, const gfx::Color& chosen) {
  const bool dark = !is_light(paper);
  const gfx::Color ink = dark ? hex(0xFFFFFF) : hex(0x000000);
  constexpr float sign_part = 0.2F;
  return {.dark = dark,
          .paper = paper,
          .ink = ink,
          .hover = dark ? hex(0x4B4B4B) : hex(0xF5F5F5),
          .pressed = dark ? hex(0x2C2C2C) : hex(0xCCCCCC),
          .off = dark ? hex(0x363636) : hex(0xEEEEEE),
          .field = dark ? hex(0x1E1E1E) : hex(0xFFFFFF),
          .field_off = dark ? hex(0x2A2A2A) : hex(0xF0F0F0),
          .gray = dark ? hex(0x8C8C8C) : hex(0x777777),
          .sign = mix(ink, paper, sign_part),
          .light = shade(paper, 1.4F),
          .edge = shade(paper, 0.895F),
          .line = shade(paper, 0.4F),
          .soft = shade(paper, 0.665F),
          .trough = shade(paper, 0.85F),
          .trough_edge = shade(paper, 0.77F),
          .etched = shade(paper, 1.065F),
          .chosen = chosen,
          .chosen_text = is_light(chosen) ? hex(0x000000) : hex(0xFFFFFF)};
}

Caption caption_of(const Theme& theme, bool focus) {
  const gfx::Color white = hex(0xFFFFFF);
  if (!focus) {
    const gfx::Color bar = shade(theme.paper, 0.94F);
    const float light = theme.dark ? 0.06F : 0.55F;
    return {.bar = bar,
            .area = bar,
            .outline = shade(theme.paper, 0.82F),
            .top = mix(bar, white, light),
            .bottom = mix(bar, white, light * 0.75F),
            .light = mix(bar, white, light * 1.1F),
            .edge = mix(bar, white, light * 0.75F),
            .sign = theme.dark ? theme.gray : hex(0x939393)};
  }
  const gfx::Color area = mix(theme.paper, theme.chosen, 0.25F);
  if (theme.dark) {
    return {.bar = theme.chosen,
            .area = area,
            .outline = shade(area, 0.55F),
            .top = mix(area, white, 0.14F),
            .bottom = mix(area, white, 0.06F),
            .light = mix(area, white, 0.25F),
            .edge = area,
            .sign = white};
  }
  return {.bar = theme.chosen,
          .area = area,
          .outline = shade(area, 0.73F),
          .top = mix(white, theme.chosen, 0.155F),
          .bottom = mix(white, theme.chosen, 0.085F),
          .light = mix(white, theme.chosen, 0.04F),
          .edge = mix(area, white, 0.23F),
          .sign = shade(area, 0.56F)};
}

}  // namespace bluecurvelook::details
