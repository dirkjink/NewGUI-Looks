// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenlooklook/private/open_look_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace openlooklook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the light edges and what is disabled are made
  //   with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: shades_of() the surface of OpenWindows, and of a dark one.
  // Success criteria: the colors measured for the first; the second has lighter
  //   and darker edges, what is pressed stands out from it, disabled text, the
  //   arrows and the triangles are lighter than it; black has light edges too.
  // Why it matters: every edge has these shades, also those of a dark window,
  //   which nobody measured.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 1.0F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  const Shades light = shades_of(hex(0xCCCCCC));
  if (light.surface != hex(0xCCCCCC) || !is_near(light.light, hex(0xF4F4F4)) ||
      !is_near(light.dark, hex(0x666666)) ||
      !is_near(light.groove, hex(0xB7B7B7)) ||
      !is_near(light.sign, hex(0x666666)) ||
      !is_near(light.carving, hex(0xB7B7B7)) ||
      !is_near(light.disabled, hex(0x666666))) {
    return 2;
  }
  const Color window = hex(0x3A3A3A);
  const Shades dark = shades_of(window);
  if (!(dark.light.g > window.g) || !(dark.dark.g < window.g) ||
      !(dark.groove.g < window.g) || !(dark.disabled.g > dark.light.g) ||
      !(dark.sign.g > dark.light.g) || !(dark.carving.g > dark.light.g) ||
      !(shades_of(hex(0x000000)).light.g > 0)) {
    return 3;
  }

  // What is tested: faded() shades.
  // Success criteria: the surface stays; every edge lies between its color and
  //   the surface.
  // Why it matters: it is how one sees that a control is disabled.
  const Shades pale = faded(light);
  if (pale.surface != light.surface || !(pale.light.g < light.light.g) ||
      !(pale.light.g > light.surface.g) || !(pale.dark.g > light.dark.g) ||
      !(pale.sign.g > light.sign.g)) {
    return 4;
  }

  const Color green = hex(0x3A9104);
  // What is tested: text_on() dark and light colors.
  // Success criteria: white on green and on black, black on yellow and on
  //   white.
  // Why it matters: disabled text is mixed from it; the window's color may be
  // of
  //   any brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(own_accent) != white || text_on(green) != white ||
      text_on(black) != white || text_on(hex(0xF9E440)) != black ||
      text_on(white) != black) {
    return 5;
  }
  return 0;
}
