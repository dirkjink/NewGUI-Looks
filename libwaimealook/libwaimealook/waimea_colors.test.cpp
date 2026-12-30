// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwaimealook/private/waimea_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace waimealook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// A pixel of the original's surfaces.
struct Place {
  Face face;
  float x = 0;
  float y = 0;
  std::uint32_t color = 0;
};

}  // namespace

int main() {
  // What is tested: color_at() of the title bar, 300 x 17, and of the green
  //   edge, 248 x 3, at places measured in the original, and of what is chosen
  //   at its two ends.
  // Success criteria: the measured colors, but for some steps; what is chosen
  //   is dark enough for white text at both ends and gets lighter to the right.
  // Why it matters: these surfaces are what the whole look is made of.
  const Theme light = make_theme(hex(0xDFDFDF));
  const Theme dark = make_theme(hex(0x2B2B2B));
  const Face title = title_face(light, blue, true);
  const Face other = title_face(light, blue, false);
  const Face edge = edge_face(green);
  constexpr float width = 299;
  constexpr float rows = 16;
  const std::array places{
      Place{.face = title, .x = 1, .y = 0, .color = 0x5060A1},
      Place{.face = title, .x = 150 / width, .y = 8 / rows, .color = 0x949DBE},
      Place{.face = title, .x = 1 / width, .y = 1, .color = 0xDADBDD},
      Place{.face = other, .x = 1, .y = 0, .color = 0x4A5BA0},
      Place{.face = other, .x = 100 / width, .y = 14 / rows, .color = 0x5F6891},
      Place{.face = edge, .x = 1, .y = 0, .color = 0x91B199},
      Place{.face = edge, .x = 0, .y = 1, .color = 0x506058}};
  constexpr float steps = 5;
  if (!std::ranges::all_of(places, [](const Place& place) {
        return is_near(color_at(place.face, place.x, place.y), place.color,
                       steps);
      })) {
    return 1;
  }
  const Face chosen = chosen_face(blue);
  if (!is_near(color_at(chosen, 0, 1), 0x1A213F, 1) ||
      !is_near(color_at(chosen, 1, 0), 0x4D5573, 1)) {
    return 1;
  }

  // What is tested: the surfaces of black, white and a translucent
  //   color, also turned.
  // Success criteria: valid colors, no channel above 1; the opacity stays.
  // Why it matters: an accent can be any color; one with a channel above 1 is
  //   not valid, and what has it is not drawn at all.
  for (const Color& color :
       {hex(0x000000), hex(0xFFFFFF), hex(0x010000), hex(0xFFFF00, 0.5F)}) {
    const Face face = accent_face(color);
    const Face below = turned(edge_face(color));
    const Color desktop = behind(color);
    for (const Color& made :
         {face.from, face.to, below.from, below.to, desktop}) {
      if (!made.is_valid() || made.a != color.a ||
          std::max({made.r, made.g, made.b}) > 1) {
        return 2;
      }
    }
  }

  // What is tested: make_theme() for light and dark windows, text_on() and
  //   mark_on() for the style's blue and a yellow.
  // Success criteria: text can be read on windows and in fields, white on blue
  //   and black on yellow; marks differ from the fields they are in.
  // Why it matters: text in the color of what it stands on cannot be read.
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
