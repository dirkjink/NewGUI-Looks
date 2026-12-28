// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcosmiclook/private/cosmic_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>
#include <cstdint>

namespace {

using namespace cosmiclook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: nearly every color of the look is blended with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: contrast() of black and white, of a color with itself, and
  //   in both orders.
  // Success criteria: 21, 1, and the same number.
  // Why it matters: it decides whether text on an accent is light or dark.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (std::fabs(contrast(black, white) - 21) > 0.01F ||
      std::fabs(contrast(white, white) - 1) > 0.01F ||
      contrast(black, hex(0x63D0DF)) != contrast(hex(0x63D0DF), black)) {
    return 2;
  }

  // What is tested: readable_accent() with the nine accents the theme was asked
  //   for.
  // Success criteria: the same ones as in the theme become black in the light
  //   variant and stay in the dark one; the others get paler there.
  // Why it matters: links and selected rows are written in this color; a pale
  //   accent on a pale window could not be read.
  struct Case {
    std::uint32_t accent;
    bool light_stays;
    bool dark_stays;
  };
  for (const Case& check :
       {Case{.accent = 0x00525A, .light_stays = true, .dark_stays = false},
        Case{.accent = 0x9141AC, .light_stays = true, .dark_stays = false},
        Case{.accent = 0x202020, .light_stays = true, .dark_stays = false},
        Case{.accent = 0x3584E4, .light_stays = false, .dark_stays = false},
        Case{.accent = 0x63D0DF, .light_stays = false, .dark_stays = true},
        Case{.accent = 0xF37329, .light_stays = false, .dark_stays = true},
        Case{.accent = 0x33D17A, .light_stays = false, .dark_stays = true},
        Case{.accent = 0xF6D32D, .light_stays = false, .dark_stays = true},
        Case{.accent = 0xF0F0F0, .light_stays = false, .dark_stays = true}}) {
    const Color accent = hex(check.accent);
    const Color light = readable_accent(accent, false);
    const Color dark = readable_accent(accent, true);
    if (light != (check.light_stays ? accent : black) ||
        (dark == accent) != check.dark_stays ||
        contrast(dark, window_shade.dark) < 5) {
      return 3;
    }
  }
  return 0;
}
