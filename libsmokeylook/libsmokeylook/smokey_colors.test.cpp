// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsmokeylook/private/smokey_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

using namespace smokeylook::details;
using ngui::gfx::Color;

namespace {

bool keeps_brightness() {
  constexpr float most = 0.01F;
  for (const std::uint32_t original : {0xDADCE4U, 0xC0C1CCU, 0x5B6073U}) {
    const Color color = hex(original, 0.5F);
    if (tinted(color, smoke) != color) {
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
         std::ranges::all_of(face.colors, &Color::is_valid) &&
         face.line.is_valid();
}

// Whether text can be read on \a face.
bool is_readable(const Face& face, const Color& ink) {
  constexpr float readable = 0.3F;
  return std::ranges::all_of(face.colors, [&ink](const Color& color) {
    return std::fabs(brightness(color) - brightness(ink)) >= readable;
  });
}

bool has_valid_faces(const Theme& theme) {
  const TitleFaces title = title_faces(theme);
  const std::array all{button_face(theme),    hover_face(theme),
                       pressed_face(theme),   knob_face(theme),
                       gray_knob_face(theme), lane_face(theme, Flow::down),
                       tab_face(theme, true), tab_face(theme, false),
                       title.upper,           title.lower};
  return std::ranges::all_of(all, is_valid) &&
         is_readable(button_face(theme), theme.ink) &&
         is_readable(hover_face(theme), theme.ink) &&
         is_readable(pressed_face(theme), theme.ink);
}

}  // namespace

int main() {
  // What is tested: tinted() with the original's own blue, and with black,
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
  for (const std::uint32_t paper : {0xE5E5E5U, 0x3A3B3FU}) {
    for (const std::uint32_t accent : {0x8A8AA0U, 0x000000U, 0xFFE000U}) {
      const Theme theme = make_theme(hex(paper), hex(accent));
      if (theme.dark == is_light(hex(paper)) || !has_valid_faces(theme)) {
        return 2;
      }
    }
  }

  // What is tested: text_on() for the original's blue and a yellow.
  // Success criteria: white on the first, black on the second.
  // Why it matters: chosen rows have the accent as it is.
  if (text_on(smoke) != white || text_on(hex(0xFFE000)) != black) {
    return 3;
  }
  return 0;
}
