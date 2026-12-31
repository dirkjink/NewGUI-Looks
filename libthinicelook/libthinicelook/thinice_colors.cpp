// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libthinicelook/private/thinice_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace thinicelook::details {

namespace gfx = ngui::gfx;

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
          .hover = dark ? hex(0x4A4A58) : hex(0xE5E5F7),
          .pressed = dark ? hex(0x2F2F38) : hex(0xC1C1CC),
          .field = dark ? hex(0x26262E) : hex(0xE5E5F7),

          .gray = dark ? hex(0x8C8C96) : hex(0x747474),
          .chosen = chosen,
          .chosen_text = is_light(chosen) ? hex(0x000000) : hex(0xFFFFFF)};
}

}  // namespace thinicelook::details
