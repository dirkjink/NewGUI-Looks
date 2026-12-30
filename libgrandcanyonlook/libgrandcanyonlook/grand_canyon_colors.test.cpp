// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgrandcanyonlook/private/grand_canyon_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

using namespace grandcanyonlook::details;
using ngui::gfx::Color;

namespace {

bool keeps_brightness() {
  constexpr float most = 0.01F;
  for (const std::uint32_t original : {0xF4ECE6U, 0xCFB69EU, 0x756352U}) {
    const Color color = hex(original, 0.5F);
    if (tinted(color, dust) != color) {
      return false;
    }
    for (const std::uint32_t accent :
         {0x000000U, 0xFFFFFFU, 0xFFE000U, 0x000080U}) {
      const Color made = tinted(color, hex(accent));
      if (!made.is_valid() || made.a != color.a ||
          std::fabs(brightness(made) - brightness(color)) > most) {
        return false;
      }
    }
  }
  return true;
}

bool is_valid(const Face& face) {
  return face.offsets.front() == 0 && face.offsets.back() == 1 &&
         std::ranges::is_sorted(face.offsets) &&
         std::ranges::all_of(face.colors, &Color::is_valid);
}

bool is_valid(const Shell& shell) {
  const std::array all{shell.line, shell.last, shell.middle, shell.glint,
                       shell.glow};
  return std::ranges::all_of(all, &Color::is_valid) &&
         std::ranges::all_of(shell.upper, &Color::is_valid) &&
         std::ranges::all_of(shell.lower, &Color::is_valid);
}

// Whether text can be read on \a shell.
bool is_readable(const Shell& shell, const Color& ink) {
  constexpr float readable = 0.3F;
  return std::fabs(brightness(shell.middle) - brightness(ink)) >= readable;
}

bool has_valid_faces(const Theme& theme) {
  const TitleFaces title = title_faces(theme);
  const std::array shells{sand_shell(theme), rose_shell(theme)};
  return is_valid(title.upper) && is_valid(title.lower) &&
         std::ranges::all_of(shells, [&theme](const Shell& shell) {
           return is_valid(shell) && is_readable(shell, theme.ink);
         });
}

}  // namespace

int main() {
  // What is tested: tinted() with the original's own rose, and with black,
  //   white, a yellow and a dark blue, for the lightest and the darkest colors
  //   of the surfaces.
  // Success criteria: the first leaves a color as it was; the others keep how
  //   bright it is; all colors are valid and as opaque as before.
  // Why it matters: an accent can be any color; the text on these surfaces is
  //   black, and what has an invalid color is not drawn at all.
  if (!keeps_brightness()) {
    return 1;
  }

  // What is tested: every surface for light and dark windows and several
  //   accents.
  // Success criteria: valid colors at places that ascend from 0 to 1; the text
  //   of the theme can be read on buttons in every state.
  // Why it matters: a gradient with places in another order is not drawn, and
  //   nobody can read text in the color of what it stands on.
  for (const std::uint32_t paper : {0xEEEEE0U, 0x3A3934U}) {
    for (const std::uint32_t accent : {0xD8C2ADU, 0x000000U, 0xFFE000U}) {
      const Theme theme = make_theme(hex(paper), hex(accent));
      if (theme.dark == is_light(hex(paper)) || !has_valid_faces(theme)) {
        return 2;
      }
    }
  }

  // What is tested: text_on() for the original's rose and a dark blue.
  // Success criteria: black on the first, white on the second.
  // Why it matters: chosen rows have the accent as it is.
  if (text_on(dust) != black || text_on(hex(0x000080)) != white) {
    return 3;
  }
  return 0;
}
