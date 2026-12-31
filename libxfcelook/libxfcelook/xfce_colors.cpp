// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libxfcelook/private/xfce_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace xfcelook::details {

namespace gfx = ngui::gfx;

bool is_light(const gfx::Color& color) {
  constexpr float middle = 0.6F;
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b) > middle;
}

Surface surface_of(const gfx::Color& face) {
  constexpr float lighter = 1.3F;
  constexpr float darker = 0.7F;
  constexpr float first = 0.8F;
  constexpr float last = 1.8F;
  const gfx::Color light = shade(face, lighter);
  const gfx::Color dark = shade(face, darker);
  return {.face = face,
          .light = light,
          .dark = dark,
          .mid = mix(light, dark, 0.5F),
          .from = shade(face, first),
          .to = shade(face, last)};
}

Theme make_theme(const gfx::Color& paper, const gfx::Color& chosen) {
  const bool dark = !is_light(paper);
  return {.dark = dark,
          .paper = paper,
          .ink = dark ? hex(0xE6E6E6) : hex(0x000000),
          .pressed = dark ? hex(0x2C2A28) : hex(0xBFBDBB),
          .field = dark ? hex(0x282624) : hex(0xFFFFFF),
          .gray = dark ? hex(0x8C8C86) : hex(0x7F7F79),
          .chosen = chosen,
          .chosen_text = is_light(chosen) ? hex(0x000000) : hex(0xFFFFFF)};
}

}  // namespace xfcelook::details
