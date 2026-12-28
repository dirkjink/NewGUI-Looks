// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplan9look/private/plan9_colors.hpp>

#include <libngui/gfx/color.hpp>

namespace {

using namespace plan9look::details;
using ngui::gfx::Color;

float seen(const Color& color) {
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
}

}  // namespace

int main() {
  // What is tested: theme_for() with the two colors windows have.
  // Success criteria: the light theme for white, the dark one for black.
  // Why it matters: the look gets a palette only and finds the other colors by
  //   it; the wrong ones would be white on white.
  if (theme_for(hex(0xFFFFFF)).ink != hex(0x000000) ||
      theme_for(hex(0x000000)).ink != hex(0xFFFFFF)) {
    return 1;
  }

  // What is tested: inactive_frame() of a green, light and dark.
  // Success criteria: brighter than the green in a light desktop, darker in a
  //   dark one, and as opaque.
  // Why it matters: rio has no title bars; the frame alone tells which window
  //   gets the keys.
  const Color green = hex(0x3A9104);
  const Color pale = inactive_frame(green, false);
  const Color dim = inactive_frame(green, true);
  if (!(seen(pale) > seen(green) + 0.2F) || !(seen(dim) < seen(green) - 0.2F) ||
      pale.a != 1 || dim.a != 1) {
    return 2;
  }
  return 0;
}
