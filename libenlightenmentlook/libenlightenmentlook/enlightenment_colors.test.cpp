// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenmentlook/private/enlightenment_colors.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <cmath>

namespace {

using namespace enlightenmentlook::details;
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

  // What is tested: Shade::for_palette() with the accents, Shadow::reach().
  // Success criteria: the theme's gray in the light variant, its blue in the
  //   dark one; the shadows reach as far as their blur and spread say.
  // Why it matters: every color of the look is chosen with the one; the other
  //   is the room NewGUI keeps around windows and menus.
  const Palette light = Palette::light();
  const Palette dark = Palette::dark();
  if (accents.for_palette(light) != hex(0x778899) ||
      accents.for_palette(dark) != hex(0x3399FF) ||
      active_shadow.reach() != 13 || menu_shadow.reach() != 20) {
    return 2;
  }

  // What is tested: contrast() of black and white, and text_on() the theme's
  //   accents and yellow.
  // Success criteria: 21 in either order; the theme's strong text on its
  //   accents, dark on yellow.
  // Why it matters: white on a yellow accent, which a user may choose, could
  //   not be read.
  const Color white = hex(0xFFFFFF);
  const Color yellow = hex(0xF9C440);
  if (std::fabs(contrast(white, hex(0x000000)) - 21) > 0.01F ||
      contrast(white, yellow) != contrast(yellow, white) ||
      text_on(light, accents.light) != hex(0xE0E0E0) ||
      text_on(dark, accents.dark) != white || text_on(dark, yellow) == white ||
      text_on(light, yellow) == hex(0xE0E0E0)) {
    return 3;
  }
  return 0;
}
