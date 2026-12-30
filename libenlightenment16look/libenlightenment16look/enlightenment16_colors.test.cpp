// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenment16look/private/enlightenment16_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace enlightenment16look::details;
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
  // What is tested: shade() from the lower end of an active title bar to the
  //   other blues of the original.
  // Success criteria: the measured colors, but for a step of rounding.
  // Why it matters: the look knows one accent only and makes all others from
  // it.
  constexpr std::uint32_t base = 0xB3BBC7;
  constexpr std::array blues{
      Shaded{.from = base, .factor = 1.187F, .to = 0xD4DEEC},
      Shaded{.from = base, .factor = 1.224F, .to = 0xDBE5F4},
      Shaded{.from = base, .factor = 1.076F, .to = 0xC1C9D6},
      Shaded{.from = base, .factor = 1.069F, .to = 0xBFC8D5}};
  if (!std::ranges::all_of(blues, [](const Shaded& each) {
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

  // What is tested: make_theme() for light and dark windows.
  // Success criteria: surfaces get darker downwards; text can be read on
  //   windows, on both ends of a surface and in fields.
  // Why it matters: text in the color of what it stands on cannot be read.
  const Theme light = make_theme(hex(0xF4F3F2));
  const Theme dark = make_theme(hex(0x3E4043));
  if (light.dark || !dark.dark) {
    return 3;
  }
  for (const Theme& theme : {light, dark}) {
    if (theme.top.g <= theme.bottom.g ||
        std::ranges::any_of(
            std::array{theme.paper, theme.top, theme.bottom, theme.field},
            [&theme](const Color& below) {
              return is_light(theme.ink) == is_light(below);
            })) {
      return 4;
    }
  }

  // What is tested: text_on() for the look's own blues, white, a dark green and
  //   black.
  // Success criteria: dark text on the light ones, white on the dark ones.
  // Why it matters: any color can be the system's accent.
  for (const std::uint32_t below : {0xB3BBC7U, 0xFFFFFFU, 0xFFE000U}) {
    if (is_light(text_on(hex(below)))) {
      return 5;
    }
  }
  for (const std::uint32_t below : {0x5E6B80U, 0x006600U, 0x000000U}) {
    if (!is_light(text_on(hex(below)))) {
      return 6;
    }
  }
  return 0;
}
