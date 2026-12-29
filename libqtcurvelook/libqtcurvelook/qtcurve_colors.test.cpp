// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libqtcurvelook/private/qtcurve_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace qtcurvelook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// A measured shade of a color.
struct Measured {
  std::uint32_t color = 0;
  float by = 0;
  std::uint32_t shade = 0;
};

}  // namespace

int main() {
  // What is tested: shade() with the factors of the look for the colors that
  //   were measured: of buttons, windows, the blue, a green and dark windows.
  // Success criteria: the measured lines, lights and gradients, within 1 of
  //   255.
  // Why it matters: with a rule that fitted the gray only, other accents and
  //   dark windows would look wrong.
  constexpr std::array shades{
      Measured{.color = 0xDFDCD9, .by = factor::line, .shade = 0xAAA59F},
      Measured{.color = 0xDFDCD9, .by = factor::light, .shade = 0xFFFFFF},
      Measured{.color = 0xDFDCD9, .by = 1.029F, .shade = 0xE5E2E0},
      Measured{.color = 0xDFDCD9, .by = 0.864F, .shade = 0xC3BEB9},
      Measured{.color = 0xD6D2D0, .by = factor::line, .shade = 0xA39C99},
      Measured{.color = 0xD6D2D0, .by = factor::light, .shade = 0xF5F4F3},
      Measured{.color = 0xD6D2D0, .by = factor::shadow, .shade = 0xCAC6C5},
      Measured{.color = 0xD6D2D0, .by = factor::below, .shade = 0xE1DEDD},
      Measured{.color = 0xD6D2D0, .by = 0.929F, .shade = 0xC8C3C0},
      Measured{.color = 0x43ACE8, .by = factor::line, .shade = 0x2E82B1},
      Measured{.color = 0x43ACE8, .by = factor::strong, .shade = 0x2B94D0},
      Measured{.color = 0x43ACE8, .by = factor::glow, .shade = 0x50B5EF},
      Measured{.color = 0x43ACE8, .by = 1.284F, .shade = 0x82D0FE},
      Measured{.color = 0x4E9A06, .by = factor::line, .shade = 0x3A6512},
      Measured{.color = 0x4E9A06, .by = factor::strong, .shade = 0x41770E},
      Measured{.color = 0x4E9A06, .by = factor::glow, .shade = 0x53AA00},
      Measured{.color = 0x4E9A06, .by = 1.181F, .shade = 0x5CBD00},
      Measured{.color = 0x3C3C3C, .by = factor::line, .shade = 0x2C2C2C},
      Measured{.color = 0x3C3C3C, .by = factor::light, .shade = 0x454545}};
  if (!std::ranges::all_of(shades, [](const Measured& each) {
        return is_near(shade(hex(each.color), each.by), each.shade, 1);
      })) {
    return 1;
  }

  // What is tested: shade() of black, white and a translucent color.
  // Success criteria: valid colors; the opacity stays.
  // Why it matters: an accent can be any color; a division by the room black
  //   has for saturation would give a NaN, which draws nothing.
  for (const Color& color :
       {hex(0x000000), hex(0xFFFFFF), hex(0x010000), hex(0xFFFF00, 0.5F)}) {
    for (const float by : {0.0F, 0.4F, 1.0F, 3.0F}) {
      const Color shaded = shade(color, by);
      if (!shaded.is_valid() || shaded.a != color.a) {
        return 2;
      }
    }
  }

  // What is tested: over() with an opaque, a clear and a half translucent
  //   color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the tones between two colors of the theme are made with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 3;
  }

  // What is tested: skin_of() a button at rest, under the mouse and held, and
  //   disabled_color() in light and dark windows.
  // Success criteria: the measured colors of the first and the last row, the
  //   light line only while it is not held, and the measured gray of the text.
  // Why it matters: the difference between the three is the answer to the
  //   mouse.
  struct Rows {
    Tone tone = Tone::rest;
    std::uint32_t start = 0;
    std::uint32_t end = 0;
    bool light = true;
  };
  for (const Rows& rows :
       {Rows{.tone = Tone::rest, .start = 0xE5E2E0, .end = 0xDAD7D4},
        Rows{.tone = Tone::hover, .start = 0xEBE9E7, .end = 0xE0DDDB},
        Rows{.tone = Tone::pressed,
             .start = 0xC3BEB9,
             .end = 0xB9B4AF,
             .light = false}}) {
    const Skin skin = skin_of(hex(0xDFDCD9), rows.tone);
    if (!is_near(skin.face.start, rows.start, 1) ||
        !is_near(skin.face.end, rows.end, 1) ||
        (skin.light.a > 0) != rows.light) {
      return 4;
    }
  }
  const Theme light{.panel = hex(0xD6D2D0), .text = hex(0x221F1E)};
  const Theme dark{.panel = hex(0x3C3C3C), .text = hex(0xE6E6E6), .dark = true};
  if (!is_near(disabled_color(light), 0x908D8B, 1) ||
      !is_near(disabled_color(dark), 0x727272, 1)) {
    return 5;
  }

  // What is tested: text_on() dark and light colors.
  // Success criteria: white on the blue of KDE, on green and on black, black on
  //   yellow and on white.
  // Why it matters: text on the accent color takes it, which may be of any
  //   brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(own_accent) != white || text_on(hex(0x4E9A06)) != white ||
      text_on(black) != white || text_on(hex(0xF9E440)) != black ||
      text_on(white) != black) {
    return 6;
  }
  return 0;
}
