// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnextsteplook/private/nextstep_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace nextsteplook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the edges and the filled part of bars are made with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: shades_of() the two surfaces measured, the light gray and
  //   the black of a title bar, and a blue between them.
  // Success criteria: the measured edges; the blue's light edge is lighter than
  //   the blue and its dark one darker.
  // Why it matters: every edge has these shades, also those of an accent the
  //   user chose, which nobody measured.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 1.6F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  constexpr Color blue = hex(0x3465A4);
  if (!is_near(shades_of(light_gray).light, white) ||
      !is_near(shades_of(light_gray).dark, dark_gray) ||
      !is_near(shades_of(black).light, hex(0xB6B6B6)) ||
      !is_near(shades_of(black).dark, hex(0x616161)) ||
      shades_of(blue).light.g <= blue.g || shades_of(blue).dark.b >= blue.b) {
    return 2;
  }

  // What is tested: bar_color_of() black and a blue.
  // Success criteria: the dark gray of NeXTSTEP's progress bar; a paler blue.
  // Why it matters: the bar is the window's only other use of the accent.
  if (!is_near(bar_color_of(own_accent), dark_gray) ||
      bar_color_of(blue).r <= blue.r || bar_color_of(blue).a != 1) {
    return 3;
  }

  // What is tested: text_on() the grays, black and white.
  // Success criteria: black on the light gray and on white, white on the dark
  //   gray and on black, as in NeXTSTEP.
  // Why it matters: a window's title stands on the user's accent, which may be
  //   of any brightness.
  if (text_on(light_gray) != black || text_on(white) != black ||
      text_on(dark_gray) != white || text_on(black) != white) {
    return 4;
  }
  return 0;
}
