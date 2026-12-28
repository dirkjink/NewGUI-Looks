// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libworkbenchlook/private/workbench_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace workbenchlook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the edges and what is disabled are made with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: shades_of() the windows of Workbench, and of a dark one.
  // Success criteria: the measured colors for the first, those of the
  //   checkerboards as their mean; the second has a lighter edge that does not
  //   glare and a black one, the look's own blue, disabled text that is lighter
  //   than it; black has light edges too.
  // Why it matters: every edge has these shades, also those of a dark window,
  //   which nobody measured.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 1.5F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  const Shades light = shades_of(hex(0xAAAAAA));
  if (light.surface != hex(0xAAAAAA) || !is_near(light.light, hex(0xFFFFFF)) ||
      !is_near(light.dark, hex(0x000000)) ||
      !is_near(light.trough, hex(0x555555)) ||
      !is_near(light.pressed, hex(0x6688BB)) ||
      !is_near(light.disabled, hex(0x444444))) {
    return 2;
  }
  const Color window = hex(0x3A3A3A);
  const Shades dark = shades_of(window);
  if (!(dark.light.g > window.g) || !(dark.light.g < 0.7F) ||
      !is_near(dark.dark, hex(0x000000)) || !(dark.trough.g < window.g) ||
      dark.pressed != hex(0x3F5F94) || !(dark.disabled.g > window.g) ||
      !(shades_of(hex(0x000000)).light.g > 0)) {
    return 3;
  }

  // What is tested: faded() shades.
  // Success criteria: every color a quarter nearer to black, as one sees it
  //   with every fourth pixel black; that of disabled text stays.
  // Why it matters: it is how one sees that a control is disabled.
  const Shades pale = faded(light);
  if (!is_near(pale.surface, hex(0x808080)) ||
      !is_near(pale.light, hex(0xBFBFBF)) ||
      !is_near(pale.dark, hex(0x000000)) ||
      !is_near(pale.trough, hex(0x404040)) ||
      !is_near(pale.pressed, hex(0x4C668C)) ||
      pale.disabled != light.disabled) {
    return 4;
  }

  const Color green = hex(0x3A9104);
  // What is tested: text_on() dark and light colors.
  // Success criteria: white on green and on black, black on yellow and on
  //   white.
  // Why it matters: disabled text is mixed from it; the window's color may be
  //   of any brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(green) != white || text_on(black) != white ||
      text_on(hex(0xF9E440)) != black || text_on(white) != black) {
    return 5;
  }
  return 0;
}
