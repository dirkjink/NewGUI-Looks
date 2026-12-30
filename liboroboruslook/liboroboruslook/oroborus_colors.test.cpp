// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboroboruslook/private/oroborus_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace oroboruslook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// The surfaces of a title bar at one of their rows, and their colors there.
struct Row {
  float place = 0;
  std::uint32_t blue = 0;
  std::uint32_t gray = 0;
  float silver_place = 0;
  std::uint32_t silver = 0;
};

}  // namespace

int main() {
  // What is tested: color_at() of the surfaces of a title bar, at rows of the
  //   11 behind the title and of the 17 of silver.
  // Success criteria: the measured colors, but for some steps.
  // Why it matters: these surfaces are what the whole look is made of.
  constexpr std::array rows{Row{.place = 0 / 10.0F,
                                .blue = 0x6073A1,
                                .gray = 0x808080,
                                .silver_place = 0 / 16.0F,
                                .silver = 0xE5E5E5},
                            Row{.place = 1 / 10.0F,
                                .blue = 0x798BC0,
                                .gray = 0x9C9C9C,
                                .silver_place = 2 / 16.0F,
                                .silver = 0xF1F1F1},
                            Row{.place = 3 / 10.0F,
                                .blue = 0x5F6996,
                                .gray = 0x7A7A7A,
                                .silver_place = 5 / 16.0F,
                                .silver = 0xFDFDFD},
                            Row{.place = 5 / 10.0F,
                                .blue = 0x4C5A85,
                                .gray = 0x686868,
                                .silver_place = 8 / 16.0F,
                                .silver = 0xFCFCFC},
                            Row{.place = 8 / 10.0F,
                                .blue = 0x3A4575,
                                .gray = 0x575757,
                                .silver_place = 13 / 16.0F,
                                .silver = 0xBABABA},
                            Row{.place = 10 / 10.0F,
                                .blue = 0x282C57,
                                .gray = 0x3F3F3F,
                                .silver_place = 16 / 16.0F,
                                .silver = 0x919191}};
  const Theme theme = make_theme(hex(0xE5E5E5));
  constexpr float steps = 12;
  if (!std::ranges::all_of(rows, [&theme](const Row& row) {
        return is_near(color_at(accent_face(blue), row.place), row.blue,
                       steps) &&
               is_near(color_at(gray_face(theme), row.place), row.gray,
                       steps) &&
               is_near(color_at(silver_face(theme), row.silver_place),
                       row.silver, steps);
      })) {
    return 1;
  }

  // What is tested: shade() and the surfaces of black, white and a translucent
  //   color, also pressed and turned.
  // Success criteria: valid colors, no channel above 1; the opacity stays.
  // Why it matters: an accent can be any color; one with a channel above 1 is
  //   not valid, and what has it is not drawn at all.
  for (const Color& color :
       {hex(0x000000), hex(0xFFFFFF), hex(0x010000), hex(0xFFFF00, 0.5F)}) {
    const Face face = accent_face(color);
    const Face pressed = pressed_face(color);
    const Face other = turned(face);
    for (const Color& made :
         {shade(color, 0), shade(color, 3), face.from, face.high, face.low,
          face.to, pressed.from, pressed.high, pressed.low, pressed.to,
          other.from, other.high, other.low, other.to}) {
      if (!made.is_valid() || made.a != color.a ||
          std::max({made.r, made.g, made.b}) > 1) {
        return 2;
      }
    }
  }

  // What is tested: make_theme() for light and dark windows, text_on() and
  //   mark_on() for pillage's blue and a yellow.
  // Success criteria: text can be read on windows and in fields, white on blue
  //   and black on yellow; marks differ from the fields they are in.
  // Why it matters: text in the color of what it stands on cannot be read.
  const Theme light = make_theme(hex(0xE5E5E5));
  const Theme dark = make_theme(hex(0x2B2B2B));
  if (light.dark || !dark.dark) {
    return 3;
  }
  for (const Theme& theme : {light, dark}) {
    if (is_light(theme.ink) == is_light(theme.paper) ||
        is_light(theme.ink) == is_light(theme.field) ||
        is_light(mark_on(theme, blue)) == is_light(theme.field)) {
      return 4;
    }
  }
  if (!is_light(text_on(blue)) || is_light(text_on(hex(0xFFE000)))) {
    return 5;
  }
  return 0;
}
