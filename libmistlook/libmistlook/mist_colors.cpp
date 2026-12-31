// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmistlook/private/mist_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace mistlook::details {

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
          .hover = dark ? hex(0x484848) : hex(0xF6F6F6),
          .pressed = dark ? hex(0x303030) : hex(0xCDCDCD),
          .field = dark ? hex(0x262626) : hex(0xFFFFFF),
          .off = dark ? hex(0x363636) : hex(0xDDDDDD),
          .gray = hex(0x888888),
          .chosen = chosen,
          .chosen_text = is_light(chosen) ? hex(0x000000) : hex(0xFFFFFF)};
}

}  // namespace mistlook::details
