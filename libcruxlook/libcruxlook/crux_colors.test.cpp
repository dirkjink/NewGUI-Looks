// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcruxlook/private/crux_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace cruxlook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// The same place of the pictures with the theme's own accent and with a green
// one.
struct Tone {
  float step = 0;
  std::uint32_t own = 0;
  std::uint32_t green = 0;
};

}  // namespace

int main() {
  // What is tested: tone() of the theme's own accent and of the green it was
  //   measured with too.
  // Success criteria: the measured colors of the title bar, of progress bars
  //   and of a thumb, with one step for both, within 2 of 255.
  // Why it matters: the theme makes all colors of its accent by this rule; one
  //   that fitted its own accent only would give others wrong colors.
  constexpr std::array tones{
      Tone{.step = 1.413F, .own = 0x98B5B7, .green = 0x97C46E},
      Tone{.step = 1.305F, .own = 0x85A7A9, .green = 0x84B952},
      Tone{.step = 1.63F, .own = 0xBED0D1, .green = 0xBDD9A2},
      Tone{.step = 1, .own = 0x508083, .green = 0x4E9A06},
      Tone{.step = 0.576F, .own = 0x2E4A4C, .green = 0x2D5903},
      Tone{.step = 0.35F, .own = 0x1C2D2E, .green = 0x1B3602}};
  if (!std::ranges::all_of(tones, [](const Tone& each) {
        return is_near(tone(hex(0x508083), each.step), each.own, 2) &&
               is_near(tone(hex(0x4E9A06), each.step), each.green, 2);
      })) {
    return 1;
  }

  // What is tested: metal() on the windows the theme has, for every gray, and
  //   on dark ones.
  // Success criteria: the gray itself; on dark windows black stays black, more
  //   gray never gives less light, and white is at most a third.
  // Why it matters: the look is written in the measured grays; edges as light
  //   as on light windows would outshine the text on dark ones.
  const Theme light = make_theme(hex(0xDDDDDD), hex(0x508083));
  const Theme dark = make_theme(hex(0x3C3C3C), hex(0x508083));
  float before = -1;
  for (std::uint32_t gray = 0; gray <= 0xFF; gray++) {
    const auto measured = static_cast<std::uint8_t>(gray);
    if (!is_near(metal(light, measured), gray * 0x010101U, 1)) {
      return 2;
    }
    const float seen = metal(dark, measured).g;
    if (seen < before || seen > 0.4F) {
      return 3;
    }
    before = seen;
  }
  if (metal(dark, 0) != hex(0x000000)) {
    return 4;
  }

  // What is tested: tone() of black, white and a translucent color, also beyond
  //   its ends.
  // Success criteria: valid colors; the opacity stays.
  // Why it matters: an accent can be any color; an invalid one draws nothing.
  for (const Color& color :
       {hex(0x000000), hex(0xFFFFFF), hex(0x010000), hex(0xFFFF00, 0.5F)}) {
    for (const float step : {-1.0F, 0.0F, 0.4F, 1.0F, 1.7F, 3.0F}) {
      const Color toned = tone(color, step);
      if (!toned.is_valid() || toned.a != color.a) {
        return 5;
      }
    }
  }

  // What is tested: make_theme() for light and dark windows.
  // Success criteria: dark text on light surfaces, light on dark ones.
  // Why it matters: text in the color of what it stands on cannot be read.
  if (is_light(light.ink) || !is_light(light.field) || !is_light(dark.ink) ||
      is_light(dark.field) || light.dark || !dark.dark) {
    return 6;
  }
  return 0;
}
