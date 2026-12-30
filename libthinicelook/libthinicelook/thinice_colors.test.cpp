// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libthinicelook/private/thinice_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace thinicelook::details;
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
  // What is tested: surface_of() of the eight surfaces that were measured:
  //   those of light windows, a green accent and those of dark windows.
  // Success criteria: the light and the dark edge as measured,
  //   within 1 of 255.
  // Why it matters: with factors that fitted the gray only, other accents and
  //   dark windows would look wrong.
  constexpr std::array surfaces{
      Measured{.face = 0xD3D3DD, .light = 0xFFFFFF, .dark = 0x8E8EA1},
      Measured{.face = 0xC1C1CC, .light = 0xFFFFFF, .dark = 0x838393},
      Measured{.face = 0xE5E5F7, .light = 0xFFFFFF, .dark = 0x8686C8},
      Measured{.face = 0x336699, .light = 0x3585D4, .dark = 0x2E4760},
      Measured{.face = 0x4E9A06, .light = 0x65D000, .dark = 0x375C13},
      Measured{.face = 0x3C3C46, .light = 0x4C4C5D, .dark = 0x2B2B30},
      Measured{.face = 0x4A4A58, .light = 0x5D5D75, .dark = 0x35353C},
      Measured{.face = 0x2F2F38, .light = 0x3B3B4A, .dark = 0x212126}};
  if (!std::ranges::all_of(surfaces, [](const Measured& each) {
        const Surface surface = surface_of(hex(each.face));
        return is_near(surface.light, each.light, 1) &&
               is_near(surface.dark, each.dark, 1);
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
  const Theme light = make_theme(hex(0xD3D3DD), hex(0x336699));
  const Theme dark = make_theme(hex(0x3C3C46), hex(0xFFE000));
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
