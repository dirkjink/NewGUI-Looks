// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libraleighlook/private/raleigh_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace raleighlook::details {

namespace gfx = ngui::gfx;

bool is_light(const gfx::Color& color) {
  constexpr float middle = 0.6F;
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b) > middle;
}

Surface surface_of(const gfx::Color& face) {
  constexpr float lighter = 1.3F;
  constexpr float darker = 0.7F;
  const gfx::Color light = shade(face, lighter);
  const gfx::Color dark = shade(face, darker);
  return {.face = face,
          .light = light,
          .dark = dark,
          .mid = mix(light, dark, 0.5F)};
}

Theme make_theme(const gfx::Color& paper, const gfx::Color& chosen) {
  const bool dark = !is_light(paper);
  return {.dark = dark,
          .paper = paper,
          .ink = dark ? hex(0xE6E6E6) : hex(0x000000),
          .hover = dark ? hex(0x4C4B49) : hex(0xEEEBE7),
          .pressed = dark ? hex(0x2E2D2C) : hex(0xC4C2BD),
          .field = dark ? hex(0x262524) : hex(0xFFFFFF),
          .field_off = dark ? paper : hex(0xEEEBE7),
          .gray = dark ? hex(0x8C8C8C) : hex(0x757575),
          .chosen = chosen,
          .chosen_text = is_light(chosen) ? hex(0x000000) : hex(0xFFFFFF)};
}

}  // namespace raleighlook::details
