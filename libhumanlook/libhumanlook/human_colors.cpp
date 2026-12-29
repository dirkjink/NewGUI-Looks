// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libhumanlook/private/human_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace humanlook::details {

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

gfx::Color gleam(const Theme& theme, float strength) {
  constexpr float on_dark = 0.12F;
  return hex(0xFFFFFF, theme.dark ? strength * on_dark : strength);
}

gfx::Color shadow(float strength) { return hex(0x000000, strength); }

Theme make_theme(const gfx::Color& paper, const gfx::Color& accent,
                 const gfx::Color& chosen, const gfx::Color& title) {
  const bool dark = !is_light(paper);
  return {.dark = dark,
          .paper = paper,
          .ink = dark ? hex(0xE6E6E6) : hex(0x101010),
          .field = dark ? hex(0x262422) : hex(0xFFFFFF),
          .gray = dark ? hex(0x8C8882) : shade(paper, factor::off_line),
          .accent = accent,
          .chosen = chosen,
          .chosen_text = is_light(chosen) ? hex(0x000000) : hex(0xFFFFFF),
          .title = title};
}

}  // namespace humanlook::details
