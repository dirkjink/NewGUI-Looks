// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmetallook/private/metal_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace metallook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the tones between two colors of the theme are made with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: the colors that follow from those of Metal's theme Ocean.
  // Success criteria: the measured ones, but for rounding: the gray of disabled
  //   text, the start of a surface, and the chosen tab; the last stays a valid
  //   color for the lightest theme.
  // Why it matters: another palette gets its colors by the same rules; that
  //   they give Ocean's is what shows that the rules are Metal's.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 1.5F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  Theme ocean{.panel = hex(0xEEEEEE),
              .text = hex(0x333333),
              .light = hex(0xFFFFFF),
              .shade = hex(0xB8CFE5),
              .line = hex(0x7A8A99),
              .strong = hex(0xA3B8CC),
              .frame = hex(0x6382BF)};
  if (!is_near(disabled_color(ocean), hex(0x999999)) ||
      !is_near(face_start(ocean), hex(0xDDE8F3)) ||
      !is_near(page_color(ocean), hex(0xC8DDF2))) {
    return 2;
  }
  ocean.shade = hex(0xFFFFFF);
  if (page_color(ocean) != hex(0xFFFFFF)) {
    return 3;
  }

  const Color green = hex(0x3A9104);
  // What is tested: text_on() dark and light colors.
  // Success criteria: white on green and on black, Metal's dark gray on
  //   yellow and on white.
  // Why it matters: text on the accent color takes it, which may be of any
  //   brightness.
  const Color black = hex(0x000000);
  const Color dark = hex(0x333333);
  const Color white = hex(0xFFFFFF);
  if (text_on(green) != white || text_on(black) != white ||
      text_on(hex(0xF9E440)) != dark || text_on(white) != dark) {
    return 4;
  }
  return 0;
}
