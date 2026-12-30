// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsawfishlook/private/sawfish_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace sawfishlook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// A surface at a row of the title bar, and its color there.
struct Row {
  float place = 0;
  std::uint32_t blue = 0;
  std::uint32_t gray = 0;
  std::uint32_t silver = 0;
};

}  // namespace

int main() {
  // What is tested: color_at() of the surfaces of a title bar, at rows of
  // its 15. Success criteria: the measured colors, but for some steps. Why it
  // matters: these three surfaces are what the whole look is made of.
  constexpr std::array rows{
      Row{.place = 0, .blue = 0x6382C6, .gray = 0x949494, .silver = 0xEAEAEA},
      Row{.place = 4 / 14.0F,
          .blue = 0x587AB9,
          .gray = 0x878787,
          .silver = 0xDADADA},
      Row{.place = 7 / 14.0F,
          .blue = 0x4E71AD,
          .gray = 0x7E7E7E,
          .silver = 0xC6C6C6},
      Row{.place = 10 / 14.0F,
          .blue = 0x4369A1,
          .gray = 0x747474,
          .silver = 0xB0B0B0},
      Row{.place = 1, .blue = 0x376094, .gray = 0x6B6B6B, .silver = 0x9D9D9D}};
  const Theme theme = make_theme(hex(0xDADADA));
  constexpr float steps = 5;
  if (!std::ranges::all_of(rows, [&theme](const Row& row) {
        return is_near(color_at(accent_face(blue), row.place), row.blue,
                       steps) &&
               is_near(color_at(gray_face(theme), row.place), row.gray,
                       steps) &&
               is_near(color_at(silver_face(theme), row.place), row.silver,
                       steps);
      })) {
    return 1;
  }

  // What is tested: shade() and the surfaces of black, white and a translucent
  //   color, also held.
  // Success criteria: valid colors, no channel above 1; the opacity stays.
  // Why it matters: an accent can be any color; one with a channel above 1 is
  //   not valid, and what has it is not drawn at all.
  for (const Color& color :
       {hex(0x000000), hex(0xFFFFFF), hex(0x010000), hex(0xFFFF00, 0.5F)}) {
    const Face face = accent_face(color);
    const Face turned = held(face);
    for (const Color& made :
         {shade(color, 0), shade(color, 3), face.from, face.middle, face.to,
          face.high, turned.from, turned.middle, turned.to, turned.high}) {
      if (!made.is_valid() || made.a != color.a ||
          std::max({made.r, made.g, made.b}) > 1) {
        return 2;
      }
    }
  }

  // What is tested: make_theme() for light and dark windows, text_on() and
  //   mark_on() for microGUI's blue and a yellow.
  // Success criteria: text can be read on windows and in fields, white on blue
  //   and black on yellow; marks differ from the fields they are in.
  // Why it matters: text in the color of what it stands on cannot be read.
  const Theme light = make_theme(hex(0xDADADA));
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
