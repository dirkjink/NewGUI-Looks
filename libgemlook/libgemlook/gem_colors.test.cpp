// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgemlook/private/gem_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace gemlook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the tones between black and white are made with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: inks_from() black on white and white on black.
  // Success criteria: both colors as given; gray in their middle, and the light
  //   tone a quarter from the paper to the ink.
  // Why it matters: these stand for the patterns of GEM, from which one tells
  //   what is disabled or pressed.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 1.5F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  const Inks light = inks_from(hex(0xFFFFFF), hex(0x000000));
  if (light.paper != hex(0xFFFFFF) || light.ink != hex(0x000000) ||
      !is_near(light.gray, hex(0x808080)) ||
      !is_near(light.tint, hex(0xBFBFBF))) {
    return 2;
  }
  const Inks dark = inks_from(hex(0x000000), hex(0xFFFFFF));
  if (!is_near(dark.gray, hex(0x808080)) ||
      !is_near(dark.tint, hex(0x404040))) {
    return 3;
  }

  const Color green = hex(0x3A9104);
  // What is tested: text_on() dark and light colors.
  // Success criteria: white on green and on black, black on yellow and on
  //   white.
  // Why it matters: text on the accent color takes it, which may be of any
  //   brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(green) != white || text_on(black) != white ||
      text_on(hex(0xF9E440)) != black || text_on(white) != black) {
    return 4;
  }
  return 0;
}
