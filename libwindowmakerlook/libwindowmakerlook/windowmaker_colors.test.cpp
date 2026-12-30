// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowmakerlook/private/windowmaker_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace windowmakerlook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// A color, and what shift() is to make of it.
struct Shifted {
  std::uint32_t from = 0;
  float amount = 0;
  std::uint32_t to = 0;
};

}  // namespace

int main() {
  // What is tested: shift() from the colors of a title bar with and without the
  //   focus to those of its edges, which were measured.
  // Success criteria: the measured edges, exactly.
  // Why it matters: the edges of any accent are made this way; without the
  //   limits a channel would leave the valid range.
  constexpr float up = 80.0F / 255;
  constexpr float down = -40.0F / 255;
  constexpr std::array edges{
      Shifted{.from = 0x620819, .amount = up, .to = 0xB25869},
      Shifted{.from = 0x73091D, .amount = up, .to = 0xC3596D},
      Shifted{.from = 0x74091D, .amount = down, .to = 0x4C0000},
      Shifted{.from = 0xC6B9AE, .amount = down, .to = 0x9E9186},
      Shifted{.from = 0xC6B9AE, .amount = up, .to = 0xFFFFFE}};
  if (!std::ranges::all_of(edges, [](const Shifted& each) {
        return is_near(shift(hex(each.from), each.amount), each.to, 0);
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

  // What is tested: make_theme() for light and dark windows.
  // Success criteria: the measured groove, the mean of the window's color and
  //   its shadow; text and marks can be read on windows, in fields and on what
  //   is chosen.
  // Why it matters: text in the color of what it stands on cannot be read.
  const Theme light = make_theme(hex(0xAEAAAE));
  const Theme dark = make_theme(hex(0x3A383A));
  if (light.dark || !dark.dark || !is_near(light.groove, 0x808080, 1)) {
    return 3;
  }
  for (const Theme& theme : {light, dark}) {
    if (is_light(theme.ink) == is_light(theme.paper) ||
        is_light(theme.ink) == is_light(theme.field) ||
        is_light(theme.chosen_text) == is_light(theme.chosen)) {
      return 4;
    }
  }
  return 0;
}
