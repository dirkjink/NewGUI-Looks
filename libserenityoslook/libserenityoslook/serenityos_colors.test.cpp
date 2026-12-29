// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libserenityoslook/private/serenityos_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace {

using namespace serenityoslook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: over() with an opaque, a clear and a half opaque color.
  // Success criteria: the color, what lies below, and the middle.
  // Why it matters: the light edges and the pattern of scroll bars are made
  //   with it.
  if (over(hex(0x000000), hex(0xFFFFFF)) != hex(0x000000) ||
      over(hex(0x000000, 0), hex(0xFFFFFF)) != hex(0xFFFFFF) ||
      over(hex(0x000000, 0.5F), hex(0xFFFFFF)) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: shades_of() the surfaces of both schemes.
  // Success criteria: the measured edges, the mean of the pattern of scroll
  // bars
  //   and what disabled text is written and embossed with.
  // Why it matters: every control has these shades; the edges of the dark
  //   scheme are its own and not tones of its surface.
  const auto is_near = [](const Color& one, const Color& other) {
    constexpr float tolerance = 1.0F / 255;
    return std::fabs(one.r - other.r) <= tolerance &&
           std::fabs(one.g - other.g) <= tolerance &&
           std::fabs(one.b - other.b) <= tolerance && one.a == other.a;
  };
  const Shades light = shades_of(hex(0xD4D0C8), false);
  if (light.surface != hex(0xD4D0C8) || light.light != hex(0xFFFFFF) ||
      light.dark != hex(0x808080) || light.darkest != hex(0x404040) ||
      !is_near(light.groove, hex(0xEAE8E4)) || light.hover != hex(0xE3DFDB) ||
      light.disabled != light.dark || light.emboss != light.light) {
    return 2;
  }
  const Shades dark = shades_of(hex(0x555555), true);
  if (dark.surface != hex(0x555555) || dark.light != hex(0x6F6F6F) ||
      dark.dark != hex(0x3D3E40) || dark.darkest != hex(0x2E2F30) ||
      !is_near(dark.groove, hex(0x626262)) || dark.hover != hex(0x696969) ||
      dark.disabled != hex(0xA0A0A0) || dark.emboss != hex(0x14141A)) {
    return 3;
  }

  // What is tested: caption_end() of the title bars of both schemes and of
  //   another color, and tab_accent() of both.
  // Success criteria: the measured colors; something lighter for the other; the
  //   chosen tab has the schemes' own accents, or the other color.
  // Why it matters: the title bar and progress bars go over into it, also from
  //   an accent the user chose.
  const Color green = hex(0x3A9104);
  if (caption_end(own_accent) != hex(0xF4CA9E) ||
      caption_end(own_dark_accent) != hex(0xB7B7DA) ||
      caption_end(inactive_caption) != hex(0xC0C0C0) ||
      caption_end(dark_inactive_caption) != hex(0xA0A0A0) ||
      !(caption_end(green).r > green.r) ||
      tab_accent(own_accent) != hex(0xAB6E4A) ||
      tab_accent(own_dark_accent) != hex(0x4D4D5F) ||
      tab_accent(green) != green) {
    return 4;
  }

  // What is tested: text_on() dark and light colors.
  // Success criteria: white on the title bar's brown, on green and on black,
  //   black on yellow and on white.
  // Why it matters: a window's title stands on the user's accent, which may be
  //   of any brightness.
  const Color black = hex(0x000000);
  const Color white = hex(0xFFFFFF);
  if (text_on(own_accent) != white || text_on(green) != white ||
      text_on(black) != white || text_on(hex(0xF9E440)) != black ||
      text_on(white) != black) {
    return 5;
  }
  return 0;
}
