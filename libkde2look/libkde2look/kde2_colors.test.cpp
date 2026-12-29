// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde2look/private/kde2_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace kde2look::details;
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
  std::uint32_t mid = 0;
  std::uint32_t edge = 0;
};

}  // namespace

int main() {
  // What is tested: make_theme() for the light and the dark windows that were
  //   measured.
  // Success criteria: the shades of the original, exactly but for rounding.
  // Why it matters: with factors that fitted the light gray only, dark windows
  //   would look wrong.
  constexpr std::array windows{Measured{.paper = 0xDCDCDC,
                                        .light = 0xFFFFFF,
                                        .midlight = 0xF2F2F2,
                                        .mid = 0xB7B7B7,
                                        .edge = 0x4E4E4E},
                               Measured{.paper = 0x3C3C3C,
                                        .light = 0x4C4C4C,
                                        .midlight = 0x424242,
                                        .mid = 0x323232,
                                        .edge = 0x151515}};
  if (!std::ranges::all_of(windows, [](const Measured& each) {
        const Theme theme = make_theme(hex(each.paper), hex(0x547098));
        return is_near(theme.light, each.light, 0) &&
               is_near(theme.midlight, each.midlight, 0) &&
               is_near(theme.mid, each.mid, 0) &&
               is_near(theme.edge, each.edge, 0);
      })) {
    return 1;
  }

  // What is tested: lighter() and darker() of the accent, as the title bar has
  //   them.
  // Success criteria: the measured colors, within 1 of 255.
  // Why it matters: a color has to keep its hue in every shade.
  const Color accent = hex(0x547098);
  if (!is_near(lighter(accent, 1.5F), 0x7EA9E4, 1) ||
      !is_near(darker(accent, 1.2F), 0x465D7E, 1) ||
      !is_near(darker(accent, 2), 0x2A384C, 1)) {
    return 2;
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
        return 3;
      }
    }
  }
  if (!(lighter(hex(0xFFFF00), 1.5F).b > 0.4F)) {
    return 4;
  }

  // What is tested: make_theme() for light and dark windows and for a dark and
  //   a light accent.
  // Success criteria: black text on light windows, light on dark ones; white
  //   text on the blue, black on a yellow; disabled text can be told from the
  //   window in both.
  // Why it matters: text in the color of what it stands on cannot be read.
  const Theme light = make_theme(hex(0xDCDCDC), accent);
  const Theme dark = make_theme(hex(0x3C3C3C), hex(0xFFE000));
  if (light.ink != hex(0x000000) || !is_light(dark.ink) ||
      light.chosen_text != hex(0xFFFFFF) || dark.chosen_text != hex(0x000000)) {
    return 5;
  }
  for (const Theme& theme : {light, dark}) {
    if (std::fabs(theme.pale.g - theme.paper.g) < 0.12F) {
      return 6;
    }
  }
  return 0;
}
