// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgreybirdlook/private/greybird_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace greybirdlook::details;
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

  // What is tested: toned() of the theme's blue with the tones of a menu's
  //   selection, of a gray, and with a limit of the lightness.
  // Success criteria: the measured colors, but for rounding; the gray stays
  //   gray; the limit holds; the opacity stays.
  // Why it matters: every surface in the accent is derived with it, for any
  //   accent: a wrong hue would show in each of them.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 2.0F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  if (!is_near(toned(blue.light, both(1.193F)), hex(0x5EAAF9)) ||
      !is_near(toned(blue.light, both(0.8F)), hex(0x2B71BC)) ||
      !is_near(toned(blue.dark, both(1.193F)), hex(0x076CD7)) ||
      !is_near(toned(blue.dark, both(1)), blue.dark)) {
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
  //   blues and yellow.
  // Success criteria: 21 in either order; white on blue, dark on yellow.
  // Why it matters: white on a yellow accent, which a user may choose, could
  //   not be read.
  const Color white = hex(0xFFFFFF);
  if (std::fabs(contrast(white, hex(0x000000)) - 21) > 0.01F ||
      contrast(white, blue.light) != contrast(blue.light, white) ||
      text_on(blue.light) != white || text_on(blue.dark) != white ||
      text_on(hex(0xF9C440)) == white) {
    return 4;
  }
  return 0;
}
