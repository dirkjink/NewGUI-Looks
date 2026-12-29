// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libxfcelook/private/xfce_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace xfcelook::details;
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
  // What is tested: surface_of() of the six surfaces the theme was measured
  //   with: its own three, a green accent and the dark windows.
  // Success criteria: the light and the dark edge and their mean as measured,
  //   within 1 of 255.
  // Why it matters: with factors that fitted the gray only, other accents and
  //   dark windows would look wrong.
  constexpr std::array surfaces{Measured{.face = 0xEAE7E4,
                                         .light = 0xFFFFFF,
                                         .dark = 0xAAA29A,
                                         .mid = 0xD5D1CD},
                                Measured{.face = 0xBFBDBB,
                                         .light = 0xF7F6F6,
                                         .dark = 0x878482,
                                         .mid = 0xBFBDBC},
                                Measured{.face = 0x606080,
                                         .light = 0x7D7DA6,
                                         .dark = 0x464656,
                                         .mid = 0x62627E},
                                Measured{.face = 0x4E9A06,
                                         .light = 0x65D000,
                                         .dark = 0x375C13,
                                         .mid = 0x4E9609},
                                Measured{.face = 0x3C3A38,
                                         .light = 0x4F4B48,
                                         .dark = 0x292827,
                                         .mid = 0x3C3A38},
                                Measured{.face = 0x2C2A28,
                                         .light = 0x3A3633,
                                         .dark = 0x1E1D1C,
                                         .mid = 0x2C2A27}};
  if (!std::ranges::all_of(surfaces, [](const Measured& each) {
        const Surface surface = surface_of(hex(each.face));
        return is_near(surface.light, each.light, 1) &&
               is_near(surface.dark, each.dark, 1) &&
               is_near(surface.mid, each.mid, 1);
      })) {
    return 1;
  }

  // What is tested: the gradient of a surface, from surface_of()'s first to its
  //   last color, in the rows of a button of 29.
  // Success criteria: the second row of the gray, the pressed gray and the
  //   blue, and the last but two of the gray as measured, within 2 of 255.
  // Why it matters: the gradient is what one knows the theme by.
  const auto row = [](std::uint32_t face, float at) {
    const Surface surface = surface_of(hex(face));
    return mix(surface.from, surface.to, at / 29);
  };
  if (!is_near(row(0xEAE7E4, 2), 0xC4BEB7, 2) ||
      !is_near(row(0xEAE7E4, 26), 0xF9F8F7, 2) ||
      !is_near(row(0xBFBDBB, 2), 0xA19E9C, 2) ||
      !is_near(row(0x606080, 2), 0x57576C, 2)) {
    return 2;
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
        return 3;
      }
    }
  }

  // What is tested: make_theme() for light and dark windows and for a dark and
  //   a light accent.
  // Success criteria: black text on light windows, light on dark ones; white
  //   text on the blue, black on a yellow; what is pressed is darker than the
  //   window in both.
  // Why it matters: text in the color of what it stands on cannot be read, and
  //   a button has to answer to the press.
  const Theme light = make_theme(hex(0xEAE7E4), hex(0x606080));
  const Theme dark = make_theme(hex(0x3C3A38), hex(0xFFE000));
  if (light.ink != hex(0x000000) || !is_light(dark.ink) ||
      light.chosen_text != hex(0xFFFFFF) || dark.chosen_text != hex(0x000000)) {
    return 4;
  }
  for (const Theme& theme : {light, dark}) {
    if (!(theme.pressed.g < theme.paper.g)) {
      return 5;
    }
  }
  return 0;
}
