// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libyarulook/private/yaru_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <array>
#include <cmath>

namespace {

using namespace yarulook::details;
using ngui::gfx::Color;

bool near(const Color& a, const Color& b) {
  constexpr float step = 1.01F / 255;
  return std::fabs(a.r - b.r) <= step && std::fabs(a.g - b.g) <= step &&
         std::fabs(a.b - b.b) <= step && a.a == b.a;
}

}  // namespace

int main() {
  // What is tested: the tones AccentTone derives from Yaru's orange.
  // Success criteria: each equals the color measured in the theme, within one
  //   step of 8 bits a channel.
  // Why it matters: the look has no table of tones; if the rule did not give
  //   the theme's own colors, neither would its tones of another accent.
  struct Case {
    AccentTone tone;
    bool dark;
    Color expected;
  };
  const std::array cases{
      Case{.tone = mark_tone, .dark = false, .expected = hex(0xEB6637)},
      Case{.tone = mark_hover_tone, .dark = false, .expected = hex(0xEE7F58)},
      Case{.tone = mark_hover_tone, .dark = true, .expected = hex(0xEC6D40)},
      Case{.tone = mark_pressed_tone, .dark = false, .expected = hex(0xE84D17)},
      Case{.tone = mark_pressed_tone, .dark = true, .expected = hex(0xD14515)},
      Case{
          .tone = thumb_pressed_tone, .dark = false, .expected = hex(0xC34113)},
      Case{.tone = thumb_pressed_tone, .dark = true, .expected = hex(0xEE784E)},
      Case{.tone = focus_tone, .dark = false, .expected = hex(0xEF8661)},
      Case{.tone = link_tone, .dark = false, .expected = hex(0xAC3911)},
      Case{.tone = link_tone, .dark = true, .expected = hex(0xF08762)}};
  int number = 1;
  for (const Case& check : cases) {
    if (!near(check.tone.of(yaru_accent, check.dark), check.expected)) {
      return number;
    }
    number++;
  }

  // What is tested: shift_lightness() beyond white and black, and of black.
  // Success criteria: white, black, and a gray without color.
  // Why it matters: an application's accent may be any color; one at the end
  //   of the scale must not divide by zero or leave the range of a color.
  if (shift_lightness(yaru_accent, 1) != hex(0xFFFFFF) ||
      shift_lightness(yaru_accent, -1) != hex(0x000000)) {
    return 20;
  }
  const Color gray = shift_lightness(hex(0x000000), 0.5F);
  if (!gray.is_valid() || gray.r != gray.g || gray.g != gray.b) {
    return 21;
  }

  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the palette's focus color and the text selection are
  //   blended with it, since NewGUI takes them as opaque.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 22;
  }
  return 0;
}
