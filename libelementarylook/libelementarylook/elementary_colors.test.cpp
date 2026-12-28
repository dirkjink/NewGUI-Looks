// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libelementarylook/private/elementary_colors.hpp>

#include <libngui/gfx/color.hpp>

namespace {

using namespace elementarylook::details;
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

  // What is tested: darker() with the factors 1, 0.5 and 0 on a half opaque
  //   color.
  // Success criteria: the color itself, half its channels, black; the opacity
  //   stays.
  // Why it matters: borders and text on the accent are derived with it, for any
  //   accent; a changed opacity would let the window shine through.
  const Color half = hex(0x80C0FF, 0.5F);
  if (darker(half, 1) != half ||
      darker(half, 0.5F) != Color{half.r / 2, half.g / 2, half.b / 2, 0.5F} ||
      darker(half, 0) != Color{0, 0, 0, 0.5F}) {
    return 2;
  }
  return 0;
}
