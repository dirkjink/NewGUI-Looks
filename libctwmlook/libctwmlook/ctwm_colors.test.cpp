// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libctwmlook/private/ctwm_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace ctwmlook::details;
using ngui::gfx::Color;

// Whether the colors are the same but for the rounding to 8 bits.
bool is_near(const Color& actual, const Color& expected) {
  constexpr float tolerance = 1.1F / 255;
  return std::fabs(actual.r - expected.r) <= tolerance &&
         std::fabs(actual.g - expected.g) <= tolerance &&
         std::fabs(actual.b - expected.b) <= tolerance;
}

}  // namespace

int main() {
  // What is tested: shades_of() the eleven colors ctwm was measured with.
  // Success criteria: its light and dark lines, to one of 255.
  // Why it matters: the edge of a window consists of these lines only; with the
  //   user's accent no measured color is at hand.
  struct Case {
    std::uint32_t surface;
    std::uint32_t light;
    std::uint32_t dark;
  };
  constexpr auto cases = std::to_array<Case>(
      {{.surface = 0xB22222, .light = 0xD17A7A, .dark = 0x470D0D},
       {.surface = 0x4682B4, .light = 0x90B4D2, .dark = 0x1C3448},
       {.surface = 0xE6E6FA, .light = 0xF0F0FC, .dark = 0x5C5C64},
       {.surface = 0x000000, .light = 0x666666, .dark = 0x000000},
       {.surface = 0x22AA99, .light = 0x7ACCC2, .dark = 0x0D443D},
       {.surface = 0x333333, .light = 0x858585, .dark = 0x141414},
       {.surface = 0x3A9104, .light = 0x89BD68, .dark = 0x173A01},
       {.surface = 0xBEBEBE, .light = 0xD8D8D8, .dark = 0x4C4C4C},
       {.surface = 0xF9E440, .light = 0xFCEF8C, .dark = 0x635B19},
       {.surface = 0xFF8000, .light = 0xFFB366, .dark = 0x663300},
       {.surface = 0xFFFFFF, .light = 0xFFFFFF, .dark = 0x666666}});
  for (const Case& check : cases) {
    const Shades shades = shades_of(hex(check.surface));
    if (!is_near(shades.light, hex(check.light)) ||
        !is_near(shades.dark, hex(check.dark))) {
      return 1;
    }
  }
  return 0;
}
