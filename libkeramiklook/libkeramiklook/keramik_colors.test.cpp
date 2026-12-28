// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkeramiklook/private/keramik_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <array>
#include <cmath>

namespace {

using namespace keramiklook::details;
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

  // What is tested: toned(), and the colors that follow from those of KDE's
  //   schemes "Keramik" and "Dark Blue".
  // Success criteria: the measured ones, but for rounding: the lightest and the
  //   flat row of a button, the light and dark lines, disabled text, and the
  //   flat row of a disabled button; more than white is white.
  // Why it matters: another palette gets its colors by the same rules; that
  //   they give the measured ones in both schemes is what shows that the rules
  //   are Keramik's.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 4.5F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  struct Case {
    Theme theme;
    Color lightest{};
    Color flat{};
    Color light_line{};
    Color lower_line{};
    Color edge{};
    Color disabled_text{};
    Color disabled{};
  };
  const std::array<Case, 2> cases{Case{.theme = {.panel = hex(0xEAE9E8),
                                                 .text = hex(0x000000),
                                                 .base = hex(0xFFFFFF),
                                                 .button = hex(0xE6F0F9),
                                                 .accent = hex(0xA9D1FF)},
                                       .lightest = hex(0xFBFFFF),
                                       .flat = hex(0xD5DEE6),
                                       .light_line = hex(0xFFFFFF),
                                       .lower_line = hex(0xE7E7E7),
                                       .edge = hex(0x535352),
                                       .disabled_text = hex(0xC3C2C1),
                                       .disabled = hex(0xD4DBE2)},
                                  Case{.theme = {.panel = hex(0x426794),
                                                 .text = hex(0xFFFFFF),
                                                 .base = hex(0x002A4E),
                                                 .button = hex(0x426794),
                                                 .accent = hex(0x5CB3FF)},
                                       .lightest = hex(0x87A1C1),
                                       .flat = hex(0x3E608A),
                                       .light_line = hex(0x5788C3),
                                       .lower_line = hex(0x4F7BB1),
                                       .edge = hex(0x162231),
                                       .disabled_text = hex(0x37567B),
                                       .disabled = hex(0x435D7C)}};
  for (const Case& check : cases) {
    const Theme& theme = check.theme;
    const auto& tones = button_shine.middle;
    if (!is_near(toned(theme.button, tones[1].tone), check.lightest) ||
        !is_near(toned(theme.button, tones[3].tone), check.flat)) {
      return 3;
    }
    if (!is_near(light_line(theme), check.light_line) ||
        !is_near(lower_line(theme), check.lower_line) ||
        !is_near(edge_color(theme), check.edge) ||
        !is_near(disabled_color(theme), check.disabled_text)) {
      return 4;
    }
    if (!is_near(toned(dull(theme.button), tones[3].tone), check.disabled)) {
      return 5;
    }
  }

  // What is tested: text_on() dark and light colors.
  // Success criteria: white on the blue of Keramik's title bar, on green and on
  //   black, black on yellow and on white.
  // Why it matters: text on the accent color takes it, which may be of any
  //   brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(hex(0x3E91EB)) != white || text_on(hex(0x3A9104)) != white ||
      text_on(black) != white || text_on(hex(0xF9E440)) != black ||
      text_on(white) != black) {
    return 6;
  }
  return 0;
}
