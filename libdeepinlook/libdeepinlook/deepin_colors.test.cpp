// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libdeepinlook/private/deepin_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace deepinlook::details;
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

  // What is tested: lightened() of the theme's blues, of an orange as another
  //   accent, of black, white and a translucent gray.
  // Success criteria: the colors measured in the theme for these accents, but
  //   for rounding; the gray stays gray and as translucent; all the way gives
  //   white and black.
  // Why it matters: every surface in the accent is derived with it, for any
  //   accent: a wrong hue would show in each of them.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 3.0F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  if (!is_near(lightened(blue.light, 0.092F), hex(0x188FFF)) ||
      !is_near(lightened(blue.light, 0.2F), hex(0x339CFF)) ||
      !is_near(lightened(blue.light, -0.1F), hex(0x0077E6)) ||
      !is_near(lightened(hex(0xF37329), 0.092F), hex(0xF47D3D)) ||
      !is_near(lightened(blue.dark, 0), blue.dark)) {
    return 2;
  }
  if (!is_near(lightened(hex(0x404040, 0.5F), 0.5F), hex(0xA0A0A0, 0.5F)) ||
      !is_near(lightened(hex(0x000000), 0.5F), hex(0x808080)) ||
      !is_near(lightened(hex(0xFFFFFF), -0.5F), hex(0x808080)) ||
      !is_near(lightened(blue.light, 1), hex(0xFFFFFF)) ||
      !is_near(lightened(blue.light, -1), hex(0x000000))) {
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
