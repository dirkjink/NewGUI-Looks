// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libicewmlook/private/icewm_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace icewmlook::details {

namespace gfx = ngui::gfx;

gfx::Color shade(const gfx::Color& color, float factor) {
  // as the X server counts, whose colors have 16 bits: the lower eight are cut
  constexpr float most = 65535;
  constexpr float step = 256;
  constexpr float whole = 255;
  const auto tone = [&](float channel) {
    const float exact = std::clamp(channel * factor, 0.0F, 1.0F) * most;
    // a rounding of the numbers must not take a whole step
    constexpr float near = 0.01F;
    return std::min(std::floor((exact / step) + near), whole) / whole;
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
  constexpr float lighter = 4.0F / 3;
  constexpr float darker = 2.0F / 3;
  return {
      .face = face, .light = shade(face, lighter), .dark = shade(face, darker)};
}

Theme make_theme(const gfx::Color& paper, const gfx::Color& chosen) {
  const bool dark = !is_light(paper);
  return {.dark = dark,
          .paper = paper,
          .ink = dark ? hex(0xE6E6E6) : hex(0x000000),
          .field = dark ? hex(0x262424) : hex(0xFFFFFF),
          .gray = dark ? hex(0x8C8C8C) : hex(0x808080),
          .chosen = chosen,
          .chosen_text = is_light(chosen) ? hex(0x000000) : hex(0xFFFFFF)};
}

}  // namespace icewmlook::details
