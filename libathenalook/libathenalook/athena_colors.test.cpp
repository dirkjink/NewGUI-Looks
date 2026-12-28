// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libathenalook/private/athena_colors.hpp>

#include <libngui/gfx/color.hpp>

namespace {

using namespace athenalook::details;
using ngui::gfx::Color;

}  // namespace

int main() {
  // What is tested: mixed() with nothing, all and half of the second color.
  // Success criteria: the first color, the second, and the middle, opaque.
  // Why it matters: every gray of the look is made with it.
  constexpr Color black = hex(0x000000);
  constexpr Color white = hex(0xFFFFFF);
  if (mixed(white, black, 0) != white || mixed(white, black, 1) != black ||
      mixed(white, black, 0.5F) != Color{0.5F, 0.5F, 0.5F, 1}) {
    return 1;
  }

  // What is tested: title_on() twm's own color, black, white and a yellow.
  // Success criteria: twm's light gray on the dark ones, black on the others.
  // Why it matters: a window's title stands on the user's accent, which may be
  //   of any brightness.
  constexpr Color gray = hex(0xD9D9D9);
  if (title_on(own_accent) != gray || title_on(black) != gray ||
      title_on(white) != black || title_on(hex(0xF9E440)) != black) {
    return 2;
  }
  return 0;
}
