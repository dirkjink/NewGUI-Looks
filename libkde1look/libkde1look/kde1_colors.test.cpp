// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde1look/private/kde1_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace kde1look::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// The shades measured in windows of a color.
struct Measured {
  std::uint32_t paper = 0;
  std::uint32_t light = 0;
  std::uint32_t midlight = 0;
  std::uint32_t shade = 0;
};

}  // namespace

int main() {
  // What is tested: shades_of() for the light and the dark windows that were
  //   measured.
  // Success criteria: the shades of the original, exactly but for rounding.
  // Why it matters: with factors that fitted the light gray only, dark windows
  //   would look wrong.
  constexpr std::array windows{Measured{.paper = 0xC0C0C0,
                                        .light = 0xFFFFFF,
                                        .midlight = 0xDCDCDC,
                                        .shade = 0x606060},
                               Measured{.paper = 0x3C3C3C,
                                        .light = 0x5A5A5A,
                                        .midlight = 0x454545,
                                        .shade = 0x1E1E1E}};
  if (!std::ranges::all_of(windows,
                           [](const Measured& each) {
                             const Shades shades = shades_of(hex(each.paper));
                             return is_near(shades.light, each.light, 0) &&
                                    is_near(shades.midlight, each.midlight,
                                            0) &&
                                    is_near(shades.shade, each.shade, 0) &&
                                    shades.line == hex(0x000000);
                           }) ||
      !is_near(shades_of(hex(0xC0C0C0)).disabled, 0xA0A0A0, 0)) {
    return 1;
  }

  // What is tested: lighter() of black, white, a color that gets brighter than
  //   it can, and a translucent one.
  // Success criteria: valid colors within what can be shown; the opacity stays;
  //   the bright one gets paler.
  // Why it matters: an accent can be any color; a division by the brightness
  //   black has not would give a NaN, which draws nothing.
  for (const Color& color :
       {hex(0x000000), hex(0xFFFFFF), hex(0x010000), hex(0xFFFF00, 0.5F)}) {
    for (const float factor : {0.0F, 0.4F, 1.0F, 3.0F}) {
      const Color shaded = lighter(color, factor);
      const bool in_range = std::ranges::all_of(
          std::array{shaded.r, shaded.g, shaded.b},
          [](float each) { return each >= 0 && each <= 1; });
      if (!shaded.is_valid() || !in_range || shaded.a != color.a) {
        return 2;
      }
    }
  }
  if (!(lighter(hex(0xFFFF00), 1.5F).b > 0.4F)) {
    return 3;
  }

  // What is tested: text_on() a dark and a light color, and the disabled text
  //   of light and dark windows.
  // Success criteria: white text on the navy, black on a yellow; disabled text
  //   can be told from the window in both.
  // Why it matters: text in the color of what it stands on cannot be read.
  if (text_on(hex(0x000080)) != hex(0xFFFFFF) ||
      text_on(hex(0xFFE000)) != hex(0x000000)) {
    return 4;
  }
  for (const Color& paper : {hex(0xC0C0C0), hex(0x3C3C3C)}) {
    if (std::fabs(shades_of(paper).disabled.g - paper.g) < 0.12F) {
      return 5;
    }
  }
  return 0;
}
