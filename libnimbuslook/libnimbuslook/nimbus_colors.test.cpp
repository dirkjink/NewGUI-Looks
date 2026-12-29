// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnimbuslook/private/nimbus_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace nimbuslook::details;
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

  const auto is_near = [](const Color& one, const Color& other,
                          float tolerance = 2.5F) {
    return std::fabs(one.r - other.r) * 255 <= tolerance &&
           std::fabs(one.g - other.g) * 255 <= tolerance &&
           std::fabs(one.b - other.b) * 255 <= tolerance && one.a == other.a;
  };

  // What is tested: shifted() from the base colors of Nimbus to a green and the
  //   gray Nimbus made from it, and Theme::from_blue() with that green.
  // Success criteria: the colors measured in Nimbus with this green: a gray
  //   button, a default one, the middle of a pressed one and the dark lines;
  //   the same color for the same origin.
  // Why it matters: an accent gets its colors by this rule; that it gives the
  //   measured ones is what shows that it is Nimbus'.
  const Color green_base = hex(0x3A7A2E);
  const Color base = hex(0x33628C);
  const Color green_gray = hex(0x9BAC9C);
  if (!is_near(shifted(hex(0xA3B8CB), base, green_base), hex(0x9CB997)) ||
      !is_near(shifted(hex(0xF6F8FA), base, green_base), hex(0xE7E8E7), 5) ||
      !is_near(shifted(hex(0x22374A), base, green_base), hex(0x1F381A)) ||
      !is_near(shifted(hex(0xD6D9DF), own_gray, green_gray), hex(0xC7CDC7)) ||
      !is_near(shifted(hex(0xA4ABB8), own_gray, green_gray), hex(0x96A697)) ||
      shifted(hex(0x123456), base, base) != hex(0x123456)) {
    return 2;
  }
  Theme light{.panel = hex(0xD6D9DF),
              .text = hex(0x000000),
              .base = hex(0xFFFFFF),
              .line = hex(0x9297A1),
              .focus = hex(0x73A4D1),
              .accent = own_accent,
              .gray = own_gray};
  if (light.from_blue(hex(0xA3B8CB)) != hex(0xA3B8CB) ||
      light.from_gray(hex(0xD6D9DF)) != hex(0xD6D9DF)) {
    return 3;
  }

  // What is tested: disabled_skin(), disabled_color() and light().
  // Success criteria: the colors measured in Nimbus: of a disabled button, its
  //   lines and its text; white and the window's color at the ends of light().
  // Why it matters: these are rules of the look instead of measured colors.
  const Skin faint = disabled_skin(light, skin_of(light, Surface::gray));
  if (!is_near(faint.face.start, hex(0xE3E5E9)) ||
      !is_near(faint.face.third, hex(0xD6D9DF)) ||
      !is_near(faint.edge.start, hex(0xC9CCD2)) ||
      !is_near(faint.edge.end, hex(0xBCBFC5)) ||
      !is_near(disabled_color(light), hex(0x8E8F91), 4) ||
      !is_near(light.light(1), hex(0xFFFFFF)) ||
      !is_near(light.light(0), light.panel)) {
    return 4;
  }

  // What is tested: the surfaces that carry text with extreme accents, light
  //   and dark.
  // Success criteria: with yellow, black and Nimbus' own blue black text can be
  //   read on the middle of a light default button and light text on that of a
  //   dark one: at least 4.5 : 1.
  // Why it matters: text on these surfaces keeps its color, whatever accent
  //   the user has.
  const auto luminance = [](const Color& color) {
    const auto linear = [](float value) {
      return value <= 0.04045F ? value / 12.92F
                               : std::pow((value + 0.055F) / 1.055F, 2.4F);
    };
    return (0.2126F * linear(color.r)) + (0.7152F * linear(color.g)) +
           (0.0722F * linear(color.b));
  };
  Theme dark = light;
  dark.panel = hex(0x3C3F41);
  dark.text = hex(0xE6E6E6);
  dark.gray = hex(0x363B42);
  dark.dark = true;
  for (const Color& accent : {hex(0xF9E440), hex(0x000000), own_accent}) {
    light.accent = dark.accent = accent;
    const float on_light =
        luminance(skin_of(light, Surface::blue).face.third) + 0.05F;
    const float on_dark =
        luminance(skin_of(dark, Surface::blue).face.third) + 0.05F;
    if (on_light / 0.05F < 4.5F ||
        (luminance(dark.text) + 0.05F) / on_dark < 4.5F) {
      return 5;
    }
  }

  // What is tested: text_on() dark and light colors.
  // Success criteria: white on Nimbus' blue, on green and on black, black on
  //   yellow and on white.
  // Why it matters: text on the accent color takes it, which may be of any
  //   brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(own_accent) != white || text_on(hex(0x3A9104)) != white ||
      text_on(black) != white || text_on(hex(0xF9E440)) != black ||
      text_on(white) != black) {
    return 6;
  }
  return 0;
}
