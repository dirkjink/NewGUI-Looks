// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmotiflook/private/motif_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace {

using namespace motiflook::details;
using ngui::gfx::Color;

// A surface and the shades measured for it in Motif.
struct Measured {
  Color surface{};
  Color light{};
  Color dark{};
};

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the light edges and the box between on and off are made
  //   with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: shades_of() the five surfaces of CDE's default palette.
  // Success criteria: the light edge, the dark one and the pressed surface
  //   measured in Motif, but for rounding.
  // Why it matters: every edge has these shades, also those of an accent the
  //   user chose, which nobody measured.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 1.6F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  constexpr auto window = hex(0xC6B2A8);
  constexpr auto menu = hex(0x4992A7);
  constexpr auto field = hex(0x686F82);
  const auto all = {
      Measured{
          .surface = window, .light = hex(0xE7DEDA), .dark = hex(0x6B605B)},
      Measured{.surface = menu, .light = hex(0xADCED8), .dark = hex(0x244953)},
      Measured{.surface = field, .light = hex(0xBABDC6), .dark = hex(0x32353E)},
      Measured{
          .surface = own_accent, .light = hex(0xF8D9C0), .dark = hex(0x7E593B)},
      Measured{.surface = hex(0x999999),
               .light = hex(0xD2D2D2),
               .dark = hex(0x4F4F4F)}};
  if (!std::ranges::all_of(all, [&](const Measured& one) {
        const Shades shades = shades_of(one.surface);
        return shades.surface == one.surface &&
               is_near(shades.light, one.light) &&
               is_near(shades.dark, one.dark);
      })) {
    return 2;
  }
  if (!is_near(shades_of(window).select, hex(0xA8978F)) ||
      !is_near(shades_of(menu).select, hex(0x3E7C8E))) {
    return 3;
  }

  // What is tested: text_on() the surfaces of the palette, black and white.
  // Success criteria: black on the beige of windows and on white, white on the
  //   others, as in Motif.
  // Why it matters: a window's title stands on the user's accent, which may be
  //   of any brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(window) != black || text_on(white) != black ||
      text_on(menu) != white || text_on(field) != white ||
      text_on(own_accent) != white || text_on(black) != white) {
    return 4;
  }
  return 0;
}
