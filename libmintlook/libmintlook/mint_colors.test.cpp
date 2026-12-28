// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmintlook/private/mint_colors.hpp>

#include <libmintlook/mint_look.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <cmath>

namespace {

using namespace mintlook::details;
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

  // What is tested: Ink on the window of the light and the dark palette.
  // Success criteria: a gray between the window and its text: darker than the
  //   light window, lighter than the dark one, and the same laid over it.
  // Why it matters: the frame of the keyboard focus is drawn with it, on
  //   windows, buttons and the pages of tabs.
  for (const bool dark : {false, true}) {
    const ngui::look::Palette palette = mintlook::mint_palette(dark);
    const Color window = palette.get(ngui::look::ColorRole::panel_background);
    const Color ink = Ink{0.2F}.for_palette(palette);
    if ((ink.r > window.r) != dark ||
        !near(over(Ink{0.2F}.translucent(palette), window), ink)) {
      return 2;
    }
  }
  return 0;
}
