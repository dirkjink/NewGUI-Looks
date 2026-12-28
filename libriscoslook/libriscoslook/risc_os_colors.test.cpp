// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libriscoslook/private/risc_os_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace riscoslook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the edges and what is disabled are made with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: shades_of() the windows of RISC OS, and of a dark one.
  // Success criteria: the colors measured for the first; the second has lighter
  //   and darker edges, what is pressed stands out from it, disabled text is
  //   lighter than it; black has light edges too.
  // Why it matters: every edge has these shades, also those of a dark window,
  //   which nobody measured.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 1.5F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  const Shades light = shades_of(hex(0xDDDDDD));
  if (light.surface != hex(0xDDDDDD) || !is_near(light.light, hex(0xFFFFFF)) ||
      !is_near(light.dark, hex(0x777777)) ||
      !is_near(light.groove, hex(0x999999)) ||
      !is_near(light.sunken, hex(0xCCCCCC)) ||
      !is_near(light.line, hex(0xBBBBBB)) ||
      !is_near(light.disabled, hex(0x808080))) {
    return 2;
  }
  const Color window = hex(0x3A3A3A);
  const Shades dark = shades_of(window);
  if (!(dark.light.g > window.g) || !(dark.dark.g < window.g) ||
      !(dark.groove.g < window.g) || !(dark.sunken.g < window.g - 0.05F) ||
      !(dark.disabled.g > dark.light.g) ||
      !(shades_of(hex(0x000000)).light.g > 0)) {
    return 3;
  }

  // What is tested: faded() shades.
  // Success criteria: the colors measured for what is disabled; on a dark
  //   surface every color comes nearer to the light one.
  // Why it matters: it is how one sees that a control is disabled.
  const Shades pale = faded(light);
  const Shades dim = faded(dark);
  if (!is_near(pale.surface, hex(0xEEEEEE)) ||
      !is_near(pale.light, hex(0xFFFFFF)) ||
      !is_near(pale.dark, hex(0xBBBBBB)) || pale.disabled != light.disabled ||
      !(dim.surface.g > dark.surface.g) || !(dim.surface.g < dark.light.g) ||
      !(dim.dark.g > dark.dark.g)) {
    return 4;
  }

  // What is tested: slab_of() the gray and the cream of a window's frame, and a
  //   dark color.
  // Success criteria: the measured lines of both edges, and the mean of the
  //   measured grain as the surface; the dark one has lines that differ.
  // Why it matters: the cream says which window has the focus; both frames
  //   have the same edges.
  const Slab gray = slab_of(hex(0xBBBBBB));
  const Slab cream = slab_of(hex(0xEEEEBB));
  const Slab night = slab_of(hex(0x4A4A4A));
  if (!is_near(gray.face, hex(0xC6C6C6)) ||
      !is_near(gray.light, hex(0xFFFFFF)) ||
      !is_near(gray.inner_light, hex(0xDDDDDD)) ||
      !is_near(gray.inner_dark, hex(0x999999)) ||
      !is_near(gray.dark, hex(0x777777)) ||
      !is_near(cream.face, hex(0xF1F1C6)) ||
      !is_near(cream.inner_light, hex(0xF7F7DD)) ||
      !is_near(cream.inner_dark, hex(0xC3C399)) ||
      !is_near(cream.dark, hex(0x979777)) || !(night.light.g > night.face.g) ||
      !(night.light.g < 0.7F) || !(night.dark.g < night.pressed.g)) {
    return 6;
  }

  const Color green = hex(0x3A9104);
  // What is tested: text_on() dark and light colors.
  // Success criteria: white on green and on black, black on yellow and on
  //   white.
  // Why it matters: disabled text is mixed from it; the window's color may be
  //   of any brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(green) != white || text_on(black) != white ||
      text_on(hex(0xF9E440)) != black || text_on(white) != black) {
    return 5;
  }
  return 0;
}
