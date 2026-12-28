// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowsclassiclook/private/windows_classic_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace windowsclassiclook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the light edges and the pattern of scroll bars are made
  //   with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: shades_of() the surface of Windows 2000, and of a dark one.
  // Success criteria: the four colors measured for the first; the second has
  //   lighter and darker edges, and disabled text that is lighter than it.
  // Why it matters: every edge has these shades, also those of a dark window,
  //   which nobody measured.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 1.0F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  const Shades light = shades_of(hex(0xD4D0C8));
  if (light.surface != hex(0xD4D0C8) || !is_near(light.light, hex(0xFFFFFF)) ||
      !is_near(light.dark, hex(0x808080)) ||
      !is_near(light.darkest, hex(0x404040)) ||
      !is_near(light.groove, hex(0xEAE8E4)) || light.disabled != light.dark ||
      light.emboss != light.light) {
    return 2;
  }
  const Color window = hex(0x3C3A36);
  const Shades dark = shades_of(window);
  if (!(dark.light.g > window.g) || !(dark.dark.g < window.g) ||
      !(dark.darkest.g < dark.dark.g) || !(dark.disabled.g > dark.light.g) ||
      !(shades_of(hex(0x000000)).light.g > 0)) {
    return 3;
  }

  // What is tested: caption_end() of both title bars of Windows and of another
  //   color.
  // Success criteria: the measured light blue and light gray; something lighter
  //   for the other.
  // Why it matters: the title bar goes over into it, also from an accent the
  //   user chose.
  const Color green = hex(0x3A9104);
  if (caption_end(own_accent) != hex(0xA6CAF0) ||
      caption_end(inactive_caption) != hex(0xC0C0C0) ||
      !(caption_end(green).r > green.r)) {
    return 4;
  }

  // What is tested: text_on() dark and light colors.
  // Success criteria: white on the navy, on green and on black, black on yellow
  //   and on white.
  // Why it matters: a window's title stands on the user's accent, which may be
  //   of any brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(own_accent) != white || text_on(green) != white ||
      text_on(black) != white || text_on(hex(0xF9E440)) != black ||
      text_on(white) != black) {
    return 5;
  }
  return 0;
}
