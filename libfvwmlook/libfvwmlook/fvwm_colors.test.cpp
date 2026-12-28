// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfvwmlook/private/fvwm_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace fvwmlook::details;
using ngui::gfx::Color;

// Whether the colors are the same but for the rounding to 8 bits.
bool is_near(const Color& actual, const Color& expected) {
  constexpr float tolerance = 1.6F / 255;
  return std::fabs(actual.r - expected.r) <= tolerance &&
         std::fabs(actual.g - expected.g) <= tolerance &&
         std::fabs(actual.b - expected.b) <= tolerance;
}

}  // namespace

int main() {
  // What is tested: shades_of() the ten colors fvwm was measured with.
  // Success criteria: its light and dark lines, to 1.6 of 255.
  // Why it matters: the lines are what gives the frame its shape; with the
  //   user's accent no measured color is at hand.
  struct Case {
    std::uint32_t surface;
    std::uint32_t light;
    std::uint32_t dark;
  };
  constexpr auto cases = std::to_array<Case>(
      {{.surface = 0x0000FF, .light = 0x6666FF, .dark = 0x1F1F5F},
       {.surface = 0x8B0000, .light = 0xC30000, .dark = 0x341111},
       {.surface = 0x000000, .light = 0x000000, .dark = 0x000000},
       {.surface = 0x22AA99, .light = 0x26F8DE, .dark = 0x22443F},
       {.surface = 0x333333, .light = 0x474747, .dark = 0x191919},
       {.surface = 0x3A9104, .light = 0x50D100, .dark = 0x213713},
       {.surface = 0xBEBEBE, .light = 0xFFFFFF, .dark = 0x5F5F5F},
       {.surface = 0xF9E440, .light = 0xFFF7B7, .dark = 0x736B29},
       {.surface = 0xFF8000, .light = 0xFFB366, .dark = 0x5F401F},
       {.surface = 0xFFFFFF, .light = 0xFFFFFF, .dark = 0x7F7F7F}});
  for (const Case& check : cases) {
    const Shades shades = shades_of(hex(check.surface));
    if (shades.surface != hex(check.surface) ||
        !is_near(shades.light, hex(check.light)) ||
        !is_near(shades.dark, hex(check.dark))) {
      return 1;
    }
  }

  // What is tested: title_on() OpenBSD's two colors and bright ones.
  // Success criteria: OpenBSD's gray on the blue and the dark red, black on
  //   yellow, white and that gray itself.
  // Why it matters: a window's title stands on the user's accent, which may be
  //   of any brightness.
  if (title_on(own_accent) != hex(0xBEBEBE) ||
      title_on(hex(0x8B0000)) != hex(0xBEBEBE) ||
      title_on(hex(0xF9E440)) != hex(0x000000) ||
      title_on(hex(0xFFFFFF)) != hex(0x000000) ||
      title_on(hex(0xBEBEBE)) != hex(0x000000)) {
    return 2;
  }
  return 0;
}
