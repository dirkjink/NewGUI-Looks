// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libukuilook/private/ukui_colors.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <cmath>

namespace {

using namespace ukuilook::details;
using ngui::gfx::Color;
using ngui::look::Palette;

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

  // What is tested: veiled() of the window's color and the theme's blue, light
  //   and dark.
  // Success criteria: the colors measured in the theme, but for rounding.
  // Why it matters: every surface of a control is derived with it.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 2.0F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  const Palette light = Palette::light();
  const Palette dark = Palette::dark();
  if (!is_near(veiled(hex(0xF6F6F6), light, veil_rest), hex(0xDDDDDD)) ||
      !is_near(veiled(hex(0xF6F6F6), light, veil_hover), hex(0xD1D1D1)) ||
      !is_near(veiled(hex(0x2E2E2E), dark, veil_rest), hex(0x434343)) ||
      !is_near(veiled(hex(0x2E2E2E), dark, veil_pressed), hex(0x585858)) ||
      !is_near(veiled(blue, light, veil_pressed), hex(0x2C73C8)) ||
      !is_near(veiled(blue, dark, veil_pressed), hex(0x5FA6FB))) {
    return 2;
  }

  // What is tested: contrast() of black and white, and text_on() the theme's
  //   blue and yellow.
  // Success criteria: 21 in either order; white on blue, dark on yellow.
  // Why it matters: white on a yellow accent, which a user may choose, could
  //   not be read.
  const Color white = hex(0xFFFFFF);
  if (std::fabs(contrast(white, hex(0x000000)) - 21) > 0.01F ||
      contrast(white, blue) != contrast(blue, white) ||
      text_on(blue) != white || text_on(hex(0xF9C440)) == white) {
    return 3;
  }
  return 0;
}
