// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libicewmlook/private/icewm_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace icewmlook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// The shades measured on a surface.
struct Measured {
  std::uint32_t face = 0;
  std::uint32_t light = 0;
  std::uint32_t dark = 0;
};

}  // namespace

int main() {
  // What is tested: surface_of() of the six surfaces that were measured:
  //   light windows, the accent, the frame without the focus, dark windows and
  //   their accent, and a green one.
  // Success criteria: the light and the dark edge as measured,
  //   exactly.
  // Why it matters: with factors that fitted the gray only, other accents and
  //   dark windows would look wrong.
  constexpr std::array surfaces{
      Measured{.face = 0xDCD9D9, .light = 0xFFFFFF, .dark = 0x939191},
      Measured{.face = 0xC1B9AF, .light = 0xFFF7EA, .dark = 0x817B75},
      Measured{.face = 0xC2C2C2, .light = 0xFFFFFF, .dark = 0x818181},
      Measured{.face = 0x3C3A3A, .light = 0x504D4D, .dark = 0x282626},
      Measured{.face = 0x6B6257, .light = 0x8F8374, .dark = 0x47413A},
      Measured{.face = 0x4E9A06, .light = 0x68CE08, .dark = 0x346704}};
  if (!std::ranges::all_of(surfaces, [](const Measured& each) {
        const Surface surface = surface_of(hex(each.face));
        return is_near(surface.light, each.light, 0) &&
               is_near(surface.dark, each.dark, 0);
      })) {
    return 1;
  }

  // What is tested: shade() of black, white and a translucent color.
  // Success criteria: valid colors, no channel above 1; the opacity stays.
  // Why it matters: an accent can be any color; one with a channel above 1 is
  //   not valid, and what has it is not drawn at all.
  for (const Color& color :
       {hex(0x000000), hex(0xFFFFFF), hex(0x010000), hex(0xFFFF00, 0.5F)}) {
    for (const float factor : {0.0F, 0.4F, 1.0F, 3.0F}) {
      const Color shaded = shade(color, factor);
      if (!shaded.is_valid() || shaded.a != color.a ||
          std::max({shaded.r, shaded.g, shaded.b}) > 1) {
        return 2;
      }
    }
  }

  // What is tested: make_theme() for light and dark windows and for a dark and
  //   a light accent.
  // Success criteria: black text on light windows, light on dark ones; black
  //   text on the tan and on a yellow, white on a dark blue.
  // Why it matters: text in the color of what it stands on cannot be read.
  const Theme light = make_theme(hex(0xDCD9D9), hex(0xC1B9AF));
  const Theme dark = make_theme(hex(0x3C3A3A), hex(0xFFE000));
  const Theme blue = make_theme(hex(0xDCD9D9), hex(0x203080));
  if (light.dark || !dark.dark || light.ink != hex(0x000000) ||
      !is_light(dark.ink) || light.chosen_text != hex(0x000000) ||
      dark.chosen_text != hex(0x000000) || blue.chosen_text != hex(0xFFFFFF)) {
    return 3;
  }
  return 0;
}
