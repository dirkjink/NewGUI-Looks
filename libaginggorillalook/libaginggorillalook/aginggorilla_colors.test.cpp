// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaginggorillalook/private/aginggorilla_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {

using namespace aginggorillalook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

}  // namespace

int main() {
  // What is tested: toned(), and accent_face() for the gold of the original.
  // Success criteria: the two ends of the line that is nearest to the pixels of
  //   the original's round buttons; no channel leaves its range.
  // Why it matters: these surfaces are what the whole look is made of.
  const Theme light = make_theme(hex(0xDCDAD5));
  const Theme dark = make_theme(hex(0x3C3C3C));
  constexpr float steps = 8;
  const Face ball = accent_face(gold);
  if (!is_near(ball.from, 0xFEB718, steps) ||
      !is_near(ball.to, 0x8E6500, steps + 2)) {
    return 1;
  }
  if (!is_near(toned(hex(0x646464), 2), 0xC8C8C8, 1) ||
      toned(hex(0xF0F0F0), 2) != hex(0xFFFFFF)) {
    return 1;
  }

  // What is tested: the surfaces of black, white and a translucent
  //   color, also turned.
  // Success criteria: valid colors, no channel above 1; the opacity stays.
  // Why it matters: an accent can be any color; one with a channel above 1 is
  //   not valid, and what has it is not drawn at all.
  for (const Color& color :
       {hex(0x000000), hex(0xFFFFFF), hex(0x010000), hex(0xFFFF00, 0.5F)}) {
    const Face face = accent_face(color);
    const Face frame = turned(accent_face(color, Flow::down));
    for (const Color& made : {face.from, face.to, frame.from, frame.to}) {
      if (!made.is_valid() || made.a != color.a ||
          std::max({made.r, made.g, made.b}) > 1) {
        return 2;
      }
    }
  }

  // What is tested: make_theme() for light and dark windows, text_on() and
  //   mark_on() for gold and a yellow.
  // Success criteria: text can be read on windows and in fields, white on gold
  //   and black on yellow; marks differ from the fields they are in.
  // Why it matters: text in the color of what it stands on cannot be read.
  if (light.dark || !dark.dark) {
    return 3;
  }
  for (const Theme& theme : {light, dark}) {
    if (is_light(theme.ink) == is_light(theme.paper) ||
        is_light(theme.ink) == is_light(theme.field) ||
        is_light(mark_on(theme, gold)) == is_light(theme.field)) {
      return 4;
    }
  }
  if (!is_light(text_on(gold)) || is_light(text_on(hex(0xFFE000)))) {
    return 5;
  }
  return 0;
}
