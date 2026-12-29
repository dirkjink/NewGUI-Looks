// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libraleighlook/private/raleigh_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace raleighlook::details;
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
  std::uint32_t mid = 0;
};

}  // namespace

int main() {
  // What is tested: surface_of() of the eight surfaces that were measured:
  //   those of light windows, a green accent and those of dark windows.
  // Success criteria: the light and the dark edge and their mean as measured,
  //   within 1 of 255.
  // Why it matters: with factors that fitted the gray only, other accents and
  //   dark windows would look wrong.
  constexpr std::array surfaces{Measured{.face = 0xDCDAD5,
                                         .light = 0xFFFFFF,
                                         .dark = 0x9E9A91,
                                         .mid = 0xCFCDC8},
                                Measured{.face = 0xC4C2BD,
                                         .light = 0xFBFBFA,
                                         .dark = 0x8C8982,
                                         .mid = 0xC3C2BE},
                                Measured{.face = 0xEEEBE7,
                                         .light = 0xFFFFFF,
                                         .dark = 0xAFA699,
                                         .mid = 0xD7D3CC},
                                Measured{.face = 0x4B6983,
                                         .light = 0x5B89B1,
                                         .dark = 0x3A4956,
                                         .mid = 0x4B6983},
                                Measured{.face = 0x4E9A06,
                                         .light = 0x65D000,
                                         .dark = 0x375C13,
                                         .mid = 0x4E9609},
                                Measured{.face = 0x3C3B3A,
                                         .light = 0x4E4C4B,
                                         .dark = 0x292928,
                                         .mid = 0x3C3B3A},
                                Measured{.face = 0x2E2D2C,
                                         .light = 0x3C3A39,
                                         .dark = 0x201F1F,
                                         .mid = 0x2E2D2C},
                                Measured{.face = 0x4C4B49,
                                         .light = 0x63625E,
                                         .dark = 0x353433,
                                         .mid = 0x4C4B49}};
  if (!std::ranges::all_of(surfaces, [](const Measured& each) {
        const Surface surface = surface_of(hex(each.face));
        return is_near(surface.light, each.light, 1) &&
               is_near(surface.dark, each.dark, 1) &&
               is_near(surface.mid, each.mid, 1);
      })) {
    return 1;
  }

  // What is tested: shade() of black, white and a translucent color.
  // Success criteria: valid colors; the opacity stays.
  // Why it matters: an accent can be any color; a division by the room black
  //   has for saturation would give a NaN, which draws nothing.
  for (const Color& color :
       {hex(0x000000), hex(0xFFFFFF), hex(0x010000), hex(0xFFFF00, 0.5F)}) {
    for (const float factor : {0.0F, 0.4F, 1.0F, 3.0F}) {
      const Color shaded = shade(color, factor);
      if (!shaded.is_valid() || shaded.a != color.a) {
        return 2;
      }
    }
  }

  // What is tested: make_theme() for light and dark windows and for a dark and
  //   a light accent.
  // Success criteria: black text on light windows, light on dark ones; white
  //   text on the blue, black on a yellow; what is pressed is darker than the
  //   window and what the mouse is over is lighter, in both.
  // Why it matters: text in the color of what it stands on cannot be read, and
  //   a button has to answer to the press.
  const Theme light = make_theme(hex(0xDCDAD5), hex(0x4B6983));
  const Theme dark = make_theme(hex(0x3C3B3A), hex(0xFFE000));
  if (light.ink != hex(0x000000) || !is_light(dark.ink) ||
      light.chosen_text != hex(0xFFFFFF) || dark.chosen_text != hex(0x000000)) {
    return 3;
  }
  for (const Theme& theme : {light, dark}) {
    if (!(theme.pressed.g < theme.paper.g) ||
        !(theme.hover.g > theme.paper.g)) {
      return 4;
    }
  }
  return 0;
}
