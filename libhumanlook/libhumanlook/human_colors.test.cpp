// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libhumanlook/private/human_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace humanlook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// A tone measured of the look's window color, and of the one it was measured
// with in a dark variant.
struct Tone {
  float factor = 0;
  std::uint32_t light = 0;
};

}  // namespace

int main() {
  // What is tested: shade() of the color of windows.
  // Success criteria: the lines and surfaces measured, within 2 of 255.
  // Why it matters: nearly every color of the look is such a tone; one rule
  //   that fits them all is what lets the look have other colors too.
  constexpr std::array tones{
      Tone{.factor = factor::button_line, .light = 0x736A60},
      Tone{.factor = factor::line, .light = 0x81756A},
      Tone{.factor = factor::list_line, .light = 0xAA9C8F},
      Tone{.factor = factor::menu_line, .light = 0xAFA396},
      Tone{.factor = factor::off_line, .light = 0xB1A598},
      Tone{.factor = factor::bar_line, .light = 0xCBC1B7},
      Tone{.factor = 0.9F, .light = 0xDCD4CC},
      Tone{.factor = 1.02F, .light = 0xF3F0ED}};
  if (!std::ranges::all_of(tones, [](const Tone& each) {
        return is_near(shade(hex(0xEFEBE7), each.factor), each.light, 2);
      })) {
    return 1;
  }

  // What is tested: shade() of the accent, and of the title bar's color and of
  //   the green the theme was measured with too.
  // Success criteria: the lines around what the mouse is over and the ends of
  //   the title bar, within 3 of 255.
  // Why it matters: with a rule that fitted gray only, accents would look
  //   wrong.
  if (!is_near(shade(hex(0xFF6D0C), factor::accent_line), 0x8F4B1E, 3) ||
      !is_near(shade(hex(0xFF6D0C), factor::glow), 0xFFB17C, 3) ||
      !is_near(shade(hex(0xCC863E), 0.7F), 0x835D37, 3) ||
      !is_near(shade(hex(0xCC863E), 1.06F), 0xD38E47, 3) ||
      !is_near(shade(hex(0x4E9A06), 0.7F), 0x375C13, 3) ||
      !is_near(shade(hex(0x4E9A06), 0.97F), 0x4C9308, 3)) {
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

  // What is tested: make_theme() for light and dark windows and for a pale and
  //   a dark color of what is chosen; gleam() in both.
  // Success criteria: dark text on light surfaces, light on dark ones; light
  //   edges are far fainter on dark windows.
  // Why it matters: text in the color of what it stands on cannot be read, and
  //   white edges on dark windows outshine it.
  const Theme light =
      make_theme(hex(0xEFEBE7), hex(0xFF6D0C), hex(0xFFD799), hex(0xCC863E));
  const Theme dark =
      make_theme(hex(0x3C3A37), hex(0xFF6D0C), hex(0x6B4A26), hex(0xCC863E));
  if (is_light(light.ink) || !is_light(dark.ink) ||
      light.chosen_text != hex(0x000000) || dark.chosen_text != hex(0xFFFFFF)) {
    return 4;
  }
  if (gleam(light, 0.5F).a != 0.5F || !(gleam(dark, 0.5F).a < 0.1F)) {
    return 5;
  }
  return 0;
}
