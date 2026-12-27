// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libadwaitalook/private/adwaita_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace adwaitalook::details;
using ngui::gfx::Color;

bool near(const Color& a, const Color& b) {
  constexpr float step = 1.01F / 255;
  return std::fabs(a.r - b.r) <= step && std::fabs(a.g - b.g) <= step &&
         std::fabs(a.b - b.b) <= step && a.a == b.a;
}

}  // namespace

int main() {
  // What is tested: standalone_accent() of Adwaita's blue, light and dark.
  // Success criteria: the colors libadwaita 1.8 computes for it, within one
  //   step of 8 bits a channel.
  // Why it matters: the look derives the tone from any accent; if the rule did
  //   not give the theme's own colors, neither would it for another accent.
  if (!near(standalone_accent(adwaita_accent, false), hex(0x0461BE))) {
    return 1;
  }
  if (!near(standalone_accent(adwaita_accent, true), hex(0x81D0FF))) {
    return 2;
  }

  // What is tested: standalone_accent() of black, white and pure colors.
  // Success criteria: valid colors; black and white become grays; a dark accent
  //   stays as it is in the light variant.
  // Why it matters: an application's accent may be any color, also one at the
  //   end of the scale, where the conversion leaves the range of sRGB.
  for (const Color& accent : {hex(0x000000), hex(0xFFFFFF), hex(0xFF0000),
                              hex(0x00FF00), hex(0x0000FF)}) {
    for (const bool dark : {false, true}) {
      if (!standalone_accent(accent, dark).is_valid()) {
        return 20;
      }
    }
  }
  const Color gray = standalone_accent(hex(0x000000), true);
  if (std::fabs(gray.r - gray.g) > 0.01F ||
      std::fabs(gray.g - gray.b) > 0.01F || gray.r < 0.5F) {
    return 21;
  }
  if (!near(standalone_accent(hex(0x000080), false), hex(0x000080))) {
    return 23;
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
