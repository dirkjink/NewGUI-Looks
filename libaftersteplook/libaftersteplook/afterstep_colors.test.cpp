// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaftersteplook/private/afterstep_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace aftersteplook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// A color, and what shade() is to make of it.
struct Shaded {
  std::uint32_t from = 0;
  float factor = 0;
  std::uint32_t to = 0;
};

}  // namespace

int main() {
  // What is tested: shade() from the colors in the middle of AfterStep's
  //   surfaces to those of their edges.
  // Success criteria: the measured edges, but for a step of rounding.
  // Why it matters: the edges are what makes a surface look raised.
  constexpr float brighter = 1.2F;
  constexpr float darker = 0.5F;
  constexpr std::array edges{
      Shaded{.from = 0x586C7F, .factor = brighter, .to = 0x698198},
      Shaded{.from = 0x586C7F, .factor = darker, .to = 0x2C363F},
      Shaded{.from = 0x665646, .factor = brighter, .to = 0x7A6754},
      Shaded{.from = 0x665646, .factor = darker, .to = 0x332B23},
      Shaded{.from = 0x5C5B66, .factor = brighter, .to = 0x6E6D7A},
      Shaded{.from = 0x5C5B66, .factor = darker, .to = 0x2E2D33}};
  if (!std::ranges::all_of(edges, [](const Shaded& each) {
        return is_near(shade(hex(each.from), each.factor), each.to, 1);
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

  // What is tested: make_theme() for light and dark windows, text_on() and
  //   mark_on() for AfterStep's brown and a yellow.
  // Success criteria: text can be read on windows and in fields, white on brown
  //   and black on yellow; marks differ from the fields they are in.
  // Why it matters: text in the color of what it stands on cannot be read.
  const Theme light = make_theme(hex(0xD9DDE1));
  const Theme dark = make_theme(hex(0x262D33));
  if (light.dark || !dark.dark) {
    return 3;
  }
  for (const Theme& theme : {light, dark}) {
    if (is_light(theme.ink) == is_light(theme.paper) ||
        is_light(theme.ink) == is_light(theme.field) ||
        is_light(mark_on(theme, brown)) == is_light(theme.field)) {
      return 4;
    }
  }
  if (!is_light(text_on(brown)) || is_light(text_on(hex(0xFFE000)))) {
    return 5;
  }
  return 0;
}
