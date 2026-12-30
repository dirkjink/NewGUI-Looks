// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboceandreamlook/private/ocean_dream_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

using namespace oceandreamlook::details;
using ngui::gfx::Color;

namespace {

constexpr std::array all_states{State::rest, State::hover, State::pressed,
                                State::off, State::off_on};

bool is_valid(const Face& face) {
  return face.line.is_valid() && face.color.is_valid() &&
         face.light.is_valid() && face.shade.is_valid();
}

// Whether the light edge of \a face is not darker than the other one; those of
// a dark button that is pressed are nearly alike in the original too.
bool has_edges(const Face& face) {
  constexpr float alike = 0.02F;
  return is_valid(face) &&
         brightness(face.light) > brightness(face.shade) - alike;
}

bool is_readable(const Color& text, const Color& below) {
  constexpr float readable = 0.3F;
  return std::fabs(brightness(text) - brightness(below)) >= readable;
}

bool has_valid_faces(const Theme& theme) {
  return std::ranges::all_of(all_states, [&theme](State state) {
    const Face button = button_face(theme, state);
    return has_edges(button) && has_edges(knob_face(theme, state)) &&
           has_edges(stepper_face(theme, state)) &&
           has_edges(mark_face(theme, state)) &&
           divider(theme, state).is_valid() &&
           is_readable(theme.ink, button.color);
  });
}

bool has_valid_rest(const Theme& theme) {
  return has_edges(tab_face(theme, true)) &&
         has_edges(tab_face(theme, false)) && is_valid(lane_face(theme)) &&
         has_edges(field_face(theme, false)) &&
         has_edges(field_face(theme, true)) &&
         is_readable(theme.ink, theme.field) &&
         is_readable(theme.ink, theme.paper);
}

}  // namespace

int main() {
  // What is tested: every surface in every state for light and dark windows.
  // Success criteria: valid colors; the light edge is not darker than the
  //   other one; the text of the theme can be read on buttons, fields and
  //   windows.
  // Why it matters: with its edges changed over, a button at rest would look
  //   pressed, and what has an invalid color is not drawn at all.
  for (const std::uint32_t paper : {0xEEEEE0U, 0x3C3C38U}) {
    const Theme theme = make_theme(hex(paper), water);
    if (theme.dark == is_light(hex(paper)) || !has_valid_faces(theme) ||
        !has_valid_rest(theme)) {
      return 1;
    }
  }

  // What is tested: which states are sunken.
  // Success criteria: what is on or held is, also when disabled; what is at
  //   rest or under the mouse is not.
  // Why it matters: the edges are all that tells a disabled button that is on
  //   from one that is off.
  const Theme theme = make_theme(hex(0xEEEEE0), water);
  for (const State state : all_states) {
    const bool sunken = state == State::pressed || state == State::off_on;
    if (button_face(theme, state).sunken != sunken ||
        mark_face(theme, state).sunken != sunken) {
      return 2;
    }
  }

  // What is tested: text_on() for the original's blue and a yellow.
  // Success criteria: nearly white on the first, black on the second.
  // Why it matters: chosen rows have the accent as it is.
  if (text_on(water) != hex(0xF5F5F5) || text_on(hex(0xFFE000)) != black) {
    return 3;
  }

  // What is tested: mix() at both ends.
  // Success criteria: the first color and the second one.
  // Why it matters: the selection of text is a mixture; with the ends changed
  //   over it would have the full accent, on which the text cannot be read.
  if (mix(white, black, 0) != white || mix(white, black, 1) != black) {
    return 4;
  }
  return 0;
}
