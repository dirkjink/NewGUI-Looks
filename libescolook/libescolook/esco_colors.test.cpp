// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libescolook/private/esco_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {

using namespace escolook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

}  // namespace

int main() {
  // What is tested: toned() and accent_face() for the two accents measured, and
  //   for a gray one.
  // Success criteria: the measured lines at the edges of a window's frame, and
  //   the measured row in the middle of the title bar; gray stays gray.
  // Why it matters: these surfaces are what the whole look is made of.
  const Theme light = make_theme(hex(0xDCDAD5));
  const Theme dark = make_theme(hex(0x3C3C3C));
  constexpr float steps = 2;
  const Face title = accent_face(blue);
  const Face green = accent_face(hex(0x4E9A06));
  if (!is_near(title.from, 0x5B89B1, steps) ||
      !is_near(title.to, 0x3A4956, steps) ||
      !is_near(mix(title.from, title.to, 9.0F / 21), 0x4C6D8A, steps) ||
      !is_near(green.from, 0x65D000, steps) ||
      !is_near(green.to, 0x375C13, steps)) {
    return 1;
  }
  constexpr float lighter = 1.3F;
  if (!is_near(toned(hex(0x646464), lighter), 0x828282, 1) ||
      toned(hex(0x000000), lighter) != hex(0x000000)) {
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
    const Face frame = turned(frame_face(color));
    for (const Color& made :
         {face.from, face.to, frame.from, frame.light, frame.shade}) {
      if (!made.is_valid() || made.a != color.a ||
          std::max({made.r, made.g, made.b}) > 1) {
        return 2;
      }
    }
  }

  // What is tested: make_theme() for light and dark windows, text_on() and
  //   mark_on() for GTK's blue and a yellow.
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
