// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbreezelook/private/breeze_colors.hpp>

#include <libbreezelook/breeze_look.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <cmath>

namespace {

using namespace breezelook::details;
using ngui::gfx::Color;

bool near(const Color& a, const Color& b) {
  constexpr float step = 1.01F / 255;
  return std::fabs(a.r - b.r) <= step && std::fabs(a.g - b.g) <= step &&
         std::fabs(a.b - b.b) <= step && a.a == b.a;
}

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

  // What is tested: brighter() of Breeze's blue by a tenth, and of white.
  // Success criteria: #44BFFF, the color the theme gives a selected row under
  //   the mouse; white stays white.
  // Why it matters: blue is close to the end of the scale; a channel above 1
  //   is no color.
  if (!near(brighter(breeze_accent, 1.1F), hex(0x43BFFF)) ||
      brighter(hex(0xFFFFFF), 1.1F) != hex(0xFFFFFF)) {
    return 2;
  }

  // What is tested: Ink and Tint on the window of the light palette.
  // Success criteria: the theme's border #C6C8C9 and its tab under the mouse
  //   #CBE3F0.
  // Why it matters: borders and marked surfaces are computed this way for any
  //   accent; the rule has to give the theme's own colors.
  const ngui::look::Palette palette = breezelook::breeze_palette(false);
  if (!near(Ink{0.2F}.for_palette(palette), hex(0xC6C8C9)) ||
      !near(Tint{0.2F}.on(palette, ngui::look::ColorRole::panel_background),
            hex(0xCBE3F0))) {
    return 3;
  }
  return 0;
}
