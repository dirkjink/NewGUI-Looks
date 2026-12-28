// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libambiancelook/private/ambiance_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace ambiancelook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: nearly every color of the look is blended with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: a Tint of the theme's orange and of nearly the same color,
  //   and toned() of a gray, and with a limit of the lightness.
  // Success criteria: the measured color for the theme's orange, its tone, but
  //   for rounding the same, for the other one; the gray stays gray; the limit
  //   holds; the opacity stays.
  // Why it matters: every surface in the accent is derived with it, for any
  //   accent: a wrong hue would show in each of them.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 2.0F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  constexpr Tint selection{.own = hex(0xE66A37),
                           .tone = {.lightness = 0.919F, .saturation = 0.915F}};
  if (selection.of(orange) != selection.own ||
      !is_near(selection.of(hex(0xF07747)), selection.own)) {
    return 2;
  }
  const Tone paler{.lightness = 2, .saturation = 2};
  if (!is_near(toned(hex(0x404040, 0.5F), paler), hex(0x808080, 0.5F)) ||
      !is_near(toned(hex(0x808080), paler, 0.25F), hex(0x404040)) ||
      !is_near(toned(hex(0x000000), paler), hex(0x000000)) ||
      !is_near(toned(hex(0xFFFFFF), paler), hex(0xFFFFFF))) {
    return 3;
  }

  // What is tested: contrast() of black and white, and text_on() the theme's
  //   orange, a dark blue and a yellow.
  // Success criteria: 21 in either order; white, white, dark.
  // Why it matters: dark text on a dark accent, which a user may choose, could
  //   not be read.
  const Color white = hex(0xFFFFFF);
  if (std::fabs(contrast(white, hex(0x000000)) - 21) > 0.01F ||
      contrast(white, orange) != contrast(orange, white) ||
      text_on(orange) != white || text_on(hex(0x1C4A8C)) != white ||
      text_on(hex(0xF9C440)) != hex(0x3C3C3C)) {
    return 4;
  }
  return 0;
}
