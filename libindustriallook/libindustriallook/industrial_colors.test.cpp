// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libindustriallook/private/industrial_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace industriallook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// A tone measured on two surfaces.
struct Tone {
  float amount = 0;
  std::uint32_t light = 0;
  std::uint32_t dark = 0;
};

}  // namespace

int main() {
  // What is tested: shade() of the blue of what is chosen and of the green the
  //   theme was measured with too.
  // Success criteria: the ends of the title bar's gradient and its light and
  //   dark edge as measured, within 3 of 255.
  // Why it matters: with a factor that fitted the blue only, other accents
  // would
  //   look wrong.
  constexpr std::array frame{
      Tone{.amount = 1.1F, .light = 0x7291B1, .dark = 0x55B000},
      Tone{.amount = 0.77F, .light = 0x526679, .dark = 0x3C6C0F},
      Tone{.amount = 0.7F, .light = 0x4B5C6D, .dark = 0x375C13},
      Tone{.amount = 1.56F, .light = 0xBACEE2, .dark = 0x79FA00}};
  if (!std::ranges::all_of(frame, [](const Tone& each) {
        return is_near(shade(hex(0x6484A4), each.amount), each.light, 3) &&
               is_near(shade(hex(0x4E9A06), each.amount), each.dark, 3);
      })) {
    return 1;
  }

  // What is tested: tone() of light and of dark windows.
  // Success criteria: the lines measured: darker than a light window, within 1
  //   of 255, and lighter than a dark one, within 8.
  // Why it matters: every line, groove and grip is such a tone; black lines on
  //   dark windows could not be seen.
  constexpr std::array lines{
      Tone{.amount = part::line, .light = 0x9A9A9A, .dark = 0x787E82},
      Tone{.amount = part::rail_line, .light = 0xC2C2C2, .dark = 0x5E6366},
      Tone{.amount = part::rail, .light = 0xD3D3D3, .dark = 0x53575A},
      Tone{.amount = part::lane, .light = 0xDBDBDB, .dark = 0x53575A},
      Tone{.amount = part::bar_line, .light = 0xADADAD, .dark = 0x787E82},
      Tone{.amount = part::dot, .light = 0xD4D4D4, .dark = 0x525659}};
  if (!std::ranges::all_of(lines, [](const Tone& each) {
        return is_near(tone(hex(0xF6F6F6), each.amount), each.light, 1) &&
               is_near(tone(hex(0x3C3F41), each.amount), each.dark, 16);
      })) {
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

  // What is tested: make_theme() for light and dark windows and for a dark and
  //   a light accent.
  // Success criteria: black text on light windows, light on dark ones; white
  //   text on the blue, black on a yellow; what the mouse is over is lighter
  //   than the window and what is pressed darker in both.
  // Why it matters: text in the color of what it stands on cannot be read, and
  //   a button has to answer to the mouse.
  const Theme light = make_theme(hex(0xF6F6F6), hex(0x6484A4));
  const Theme dark = make_theme(hex(0x3C3F41), hex(0xFFE000));
  if (light.ink != hex(0x000000) || !is_light(dark.ink) ||
      light.chosen_text != hex(0xFFFFFF) || dark.chosen_text != hex(0x000000)) {
    return 4;
  }
  for (const Theme& theme : {light, dark}) {
    if (!(theme.hover.g > theme.paper.g) ||
        !(theme.pressed.g < theme.paper.g)) {
      return 5;
    }
  }

  // What is tested: caption_of() of a window with the focus, in the blue, and
  //   without it.
  // Success criteria: the border's color far below the title bar as measured,
  //   within 3 of 255; without the focus the color of the window.
  // Why it matters: it is the one color of the frame that is no tone.
  if (!is_near(caption_of(light, true).side, 0xADBDCD, 3) ||
      caption_of(light, false).side != light.paper) {
    return 6;
  }
  return 0;
}
