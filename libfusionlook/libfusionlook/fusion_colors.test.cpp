// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfusionlook/private/fusion_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace fusionlook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the tones between two colors of the theme are made with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: the colors that follow from Fusion's, light and dark.
  // Success criteria: the measured ones, but for rounding: what is pressed,
  //   disabled text, a button under the mouse and the default button; the
  //   lightest color stays one.
  // Why it matters: another palette gets its colors by the same rules; that
  //   they give the measured ones in both schemes is what shows that the rules
  //   are Fusion's.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 2.5F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  const Theme light{.panel = hex(0xEFEFEF),
                    .text = hex(0x000000),
                    .base = hex(0xFFFFFF),
                    .page = hex(0xFBFBFB),
                    .start = hex(0xFDFDFD),
                    .end = hex(0xEDEDED),
                    .line = hex(0xABABAB),
                    .accent = hex(0x308CC6),
                    .focus = hex(0x26709E)};
  const Theme dark{.panel = hex(0x323232),
                   .text = hex(0xF0F0F0),
                   .base = hex(0x242424),
                   .page = hex(0x3E3E3E),
                   .start = hex(0x464646),
                   .end = hex(0x3B3B3B),
                   .line = hex(0x242424),
                   .accent = hex(0x308CC6),
                   .focus = hex(0x26709E)};
  if (!is_near(pressed_color(light), hex(0xDBDBDB)) ||
      !is_near(disabled_color(light), hex(0xBEBEBE)) ||
      !is_near(light_face(light).start, hex(0xFFFFFF)) ||
      !is_near(light_face(light).end, hex(0xF6F6F6)) ||
      !is_near(default_face(light).end, hex(0xDAE3E8)) ||
      !is_near(done_line(light, light.accent), hex(0x22648D))) {
    return 2;
  }
  if (!is_near(pressed_color(dark), hex(0x373737)) ||
      !is_near(disabled_color(dark), hex(0x828282)) ||
      !is_near(light_face(dark).start, hex(0x494949)) ||
      !is_near(light_face(dark).end, hex(0x3E3E3E)) ||
      !is_near(default_face(dark).start, hex(0x454F56)) ||
      !is_near(default_face(dark).end, hex(0x3A4349)) ||
      !is_near(done_line(dark, dark.accent), dark.line)) {
    return 3;
  }

  // What is tested: text_on() dark and light colors.
  // Success criteria: white on Fusion's blue, on green and on black, black on
  //   yellow and on white.
  // Why it matters: text on the accent color takes it, which may be of any
  //   brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(light.accent) != white || text_on(hex(0x3A9104)) != white ||
      text_on(black) != white || text_on(hex(0xF9E440)) != black ||
      text_on(white) != black) {
    return 4;
  }
  return 0;
}
