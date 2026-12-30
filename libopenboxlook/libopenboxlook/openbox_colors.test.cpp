// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenboxlook/private/openbox_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace openboxlook::details;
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
  // What is tested: shade() from the color of a pressed button of Openbox to
  //   those of its edges, and lower_end() of the blue of its title bar.
  // Success criteria: the measured colors, but for some steps.
  // Why it matters: the edges are what makes a button look pressed, and with
  //   another accent they and the title bar are made this way.
  constexpr float darker = 0.75F;
  constexpr float lighter = 1.5F;
  constexpr std::array edges{
      Shaded{.from = 0x4C59A6, .factor = darker, .to = 0x39427C},
      Shaded{.from = 0x4C59A6, .factor = lighter, .to = 0x7285F9}};
  if (!is_near(lower_end(hex(0x6375CE)), 0x4A5194, 5)) {
    return 1;
  }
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

  // What is tested: make_theme() for light and dark windows.
  // Success criteria: surfaces get darker downwards; text can be read on
  //   windows, on both ends of a surface and in fields.
  // Why it matters: text in the color of what it stands on cannot be read.
  const Theme light = make_theme(hex(0xE6E6E6));
  const Theme dark = make_theme(hex(0x2E2F36));
  if (light.dark || !dark.dark) {
    return 3;
  }
  for (const Theme& theme : {light, dark}) {
    if (theme.top.g <= theme.bottom.g ||
        std::ranges::any_of(std::array{theme.paper, theme.panel, theme.top,
                                       theme.bottom, theme.field},
                            [&theme](const Color& below) {
                              return is_light(theme.ink) == is_light(below);
                            })) {
      return 4;
    }
  }
  return 0;
}
