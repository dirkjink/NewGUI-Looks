// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplastiklook/private/plastik_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <array>
#include <cmath>

namespace {

using namespace plastiklook::details;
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

  // What is tested: lit() white, almost white and dark; brighter() both blues.
  // Success criteria: white stays white; the measured light lines beside the
  //   others.
  // Why it matters: the light line is what makes edges look raised; white on
  //   almost white would be too strong.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 4.5F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  if (lit(hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      !is_near(lit(hex(0xEFEFEF)), hex(0xF8F8F8)) ||
      !is_near(lit(hex(0x426794)), hex(0x5483BD)) ||
      !is_near(brighter(hex(0x678DB2)), hex(0x86B7E7)) ||
      !is_near(brighter(hex(0x5CB3FF)), hex(0xA8D6FF))) {
    return 2;
  }

  // What is tested: the colors that follow from those of KDE's schemes
  //   "Plastik" and "Dark Blue".
  // Success criteria: the measured ones, but for rounding: the surfaces at
  //   rest, pressed, disabled and under the mouse, the lines, and disabled
  //   text.
  // Why it matters: another palette gets its colors by the same rules; that
  //   they give the measured ones in both schemes is what shows that the rules
  //   are Plastik's.
  struct Case {
    Theme theme;
    Bevel button;
    Bevel strong;
    Bevel pressed;
    Bevel disabled;
    Bevel tint;
    Color edge{};
    Color disabled_line{};
    Color disabled_text{};
  };
  const std::array<Case, 2> cases{Case{.theme = {.panel = hex(0xEFEFEF),
                                                 .text = hex(0x000000),
                                                 .base = hex(0xFFFFFF),
                                                 .button = hex(0xDDDFE4),
                                                 .line = hex(0x919294),
                                                 .accent = hex(0x678DB2),
                                                 .focus = hex(0x809FBD)},
                                       .button = {.light = hex(0xEEEFF6),
                                                  .start = hex(0xE3E5EB),
                                                  .end = hex(0xD3D5DA),
                                                  .shade = hex(0xCCCCD2)},
                                       .strong = {.light = hex(0xF4F4F8),
                                                  .start = hex(0xE7E9EF),
                                                  .end = hex(0xCFD1D6),
                                                  .shade = hex(0xC5C6CB)},
                                       .pressed = {.light = hex(0xB5B7BB),
                                                   .start = hex(0xB9BBBF),
                                                   .end = hex(0xBFC2C5),
                                                   .shade = hex(0xC4C7CB)},
                                       .disabled = {.light = hex(0xF3F3F3),
                                                    .start = hex(0xEFEFEF),
                                                    .end = hex(0xE9E9E9),
                                                    .shade = hex(0xE6E6E6)},
                                       .tint = {.light = hex(0x8EA9C5),
                                                .start = hex(0xDCDFE6),
                                                .end = hex(0xCDD0D6),
                                                .shade = hex(0x849FBA)},
                                       .edge = hex(0x898989),
                                       .disabled_line = hex(0xADADAD),
                                       .disabled_text = hex(0xC7C7C7)},
                                  Case{.theme = {.panel = hex(0x426794),
                                                 .text = hex(0xFFFFFF),
                                                 .base = hex(0x002A4E),
                                                 .button = hex(0x426794),
                                                 .line = hex(0x29425F),
                                                 .accent = hex(0x5CB3FF),
                                                 .focus = hex(0x55A3EA)},
                                       .button = {.light = hex(0x466E9E),
                                                  .start = hex(0x426997),
                                                  .end = hex(0x3D618C),
                                                  .shade = hex(0x3B5E87)},
                                       .strong = {.light = hex(0x4872A4),
                                                  .start = hex(0x436B9A),
                                                  .end = hex(0x3C5F89),
                                                  .shade = hex(0x395B83)},
                                       .pressed = {.light = hex(0x345377),
                                                   .start = hex(0x36557A),
                                                   .end = hex(0x37577E),
                                                   .shade = hex(0x395A82)},
                                       .disabled = {.light = hex(0x416896),
                                                    .start = hex(0x406593),
                                                    .end = hex(0x3F6490),
                                                    .shade = hex(0x3E638E)},
                                       .tint = {.light = hex(0x549DE2),
                                                .start = hex(0x436D9D),
                                                .end = hex(0x3E6592),
                                                .shade = hex(0x5198DB)},
                                       .edge = hex(0x253B56),
                                       .disabled_line = hex(0x2F4A6B),
                                       .disabled_text = hex(0x37567B)}};
  const auto same = [&](const Bevel& one, const Bevel& other) {
    return is_near(one.light, other.light) && is_near(one.start, other.start) &&
           is_near(one.end, other.end) && is_near(one.shade, other.shade);
  };
  for (const Case& check : cases) {
    const Theme& theme = check.theme;
    if (!same(button_bevel(theme), check.button) ||
        !same(strong_bevel(theme), check.strong) ||
        !same(pressed_bevel(theme), check.pressed) ||
        !same(disabled_bevel(theme), check.disabled)) {
      return 3;
    }
    if (!same(tinted(button_bevel(theme), theme), check.tint) ||
        !is_near(edge_color(theme), check.edge) ||
        !is_near(disabled_line(theme), check.disabled_line) ||
        !is_near(disabled_color(theme), check.disabled_text)) {
      return 4;
    }
  }
  if (!is_near(done_line(cases[0].theme, cases[0].theme.accent),
               hex(0x65788B))) {
    return 5;
  }

  // What is tested: text_on() dark and light colors.
  // Success criteria: white on Plastik's blue, on green and on black, black on
  //   yellow and on white.
  // Why it matters: text on the accent color takes it, which may be of any
  //   brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(hex(0x678DB2)) != white || text_on(hex(0x3A9104)) != white ||
      text_on(black) != white || text_on(hex(0xF9E440)) != black ||
      text_on(white) != black) {
    return 6;
  }
  return 0;
}
