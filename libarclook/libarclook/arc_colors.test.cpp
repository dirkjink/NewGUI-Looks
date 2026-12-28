// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libarclook/private/arc_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace arclook::details;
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

  // What is tested: toned() of the theme's blue with the factors of a link and
  //   of a pressed default button, of a gray, and with a limit of the
  //   lightness.
  // Success criteria: the measured color of links and the hue of the blue, but
  //   for rounding; the gray stays gray; the limit holds; the opacity stays.
  // Why it matters: links and the default button are derived with it, for any
  //   accent: a wrong hue would show in each of them.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 2.0F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  if (!is_near(toned(blue, 0.834F), hex(0x2679DB)) ||
      !is_near(toned(blue, 1.33F), hex(0xA9CAF1)) ||
      !is_near(toned(blue, 0.824F), hex(0x2477D9)) ||
      !is_near(toned(blue, 1), blue)) {
    return 2;
  }
  if (!is_near(toned(hex(0x404040, 0.5F), 2), hex(0x808080, 0.5F)) ||
      !is_near(toned(hex(0x808080), 2, 0.25F), hex(0x404040)) ||
      !is_near(toned(hex(0x000000), 2), hex(0x000000)) ||
      !is_near(toned(hex(0xFFFFFF), 2), hex(0xFFFFFF))) {
    return 3;
  }

  // What is tested: contrast() of black and white, text_on() the theme's blue
  //   and yellow, and legible_on() with the dark variant's sign on a dark blue.
  // Success criteria: 21 in either order; white on blue, dark on yellow; the
  //   dark sign stays on the theme's blue and becomes white on the dark one.
  // Why it matters: white on a yellow accent, which a user may choose, could
  //   not be read.
  const Color white = hex(0xFFFFFF);
  const Color sign = hex(0x2D323D);
  if (std::fabs(contrast(white, hex(0x000000)) - 21) > 0.01F ||
      contrast(white, blue) != contrast(blue, white) ||
      text_on(blue) != white || text_on(hex(0xF9C440)) == white ||
      legible_on(sign, blue) != sign ||
      legible_on(sign, hex(0x1A3A6B)) != white) {
    return 4;
  }
  return 0;
}
