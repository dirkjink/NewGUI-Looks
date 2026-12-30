// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgliderlook/private/glider_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

using namespace gliderlook::details;
using ngui::gfx::Color;

namespace {

constexpr std::array all_states{State::rest, State::hover, State::pressed,
                                State::off, State::off_on};

bool is_valid(const Face& face) {
  return face.upper.is_valid() && face.lower.is_valid() &&
         face.line.is_valid() && face.light.is_valid() && face.dark.is_valid();
}

// Whether the lines of \a face are where they belong, and its surface gets
// darker downwards, or stays as it is.
bool is_whole(const Face& face) {
  return is_valid(face) && brightness(face.light) > brightness(face.line) &&
         brightness(face.line) > brightness(face.dark) &&
         brightness(face.upper) >= brightness(face.lower);
}

bool is_readable(const Color& text, const Color& below) {
  constexpr float readable = 0.3F;
  return std::fabs(brightness(text) - brightness(below)) >= readable;
}

bool has_whole_faces(const Theme& theme) {
  return std::ranges::all_of(all_states,
                             [&theme](State state) {
                               const Face button = button_face(theme, state);
                               return is_whole(button) &&
                                      is_whole(knob_face(theme, state)) &&
                                      is_readable(theme.ink, button.upper) &&
                                      is_readable(theme.ink, button.lower);
                             }) &&
         std::ranges::all_of(std::array{false, true}, [&theme](bool on) {
           return is_whole(tab_face(theme, on)) &&
                  is_whole(lane_face(theme, on)) &&
                  is_whole(field_face(theme, on)) &&
                  is_readable(theme.ink, tab_face(theme, on).upper) &&
                  is_readable(theme.ink, field_face(theme, on).upper);
         });
}

bool is_near(const Color& color, const Color& expected) {
  // one step of eight bits, and a bit for the rounding of the original
  constexpr float step = 1.6F / 255;
  return std::fabs(color.r - expected.r) <= step &&
         std::fabs(color.g - expected.g) <= step &&
         std::fabs(color.b - expected.b) <= step;
}

// A color of the original that it makes of another one.
struct Shade {
  std::uint32_t color = 0;
  float factor = 1;
  std::uint32_t expected = 0;
};

bool has_measured_frame(const FrameColors& colors) {
  return is_near(colors.light, hex(0xD8E3EF)) &&
         is_near(colors.shade, hex(0x536578)) &&
         is_near(colors.side, hex(0xB0BCC9)) &&
         is_near(colors.corner, hex(0x3A4149)) &&
         is_near(colors.corner_below, hex(0x4E5E6F));
}

}  // namespace

int main() {
  // What is tested: every surface in every state for light and dark windows.
  // Success criteria: valid colors; the middle line is between the light and
  //   the dark one; no surface gets lighter downwards; the text of the theme
  //   can be read on all of them.
  // Why it matters: with its lines changed over, a button at rest would look
  //   pressed, and what has an invalid color is not drawn at all.
  for (const std::uint32_t paper : {0xEAE8E3U, 0x3C3C3CU}) {
    const Theme theme = make_theme(hex(paper), steel);
    if (theme.dark == is_light(hex(paper)) || !has_whole_faces(theme)) {
      return 1;
    }
  }

  // What is tested: which states are sunken.
  // Success criteria: what is on or held is, also when disabled; what is at
  //   rest or under the mouse is not; lanes and fields are, tabs are not.
  // Why it matters: the lines are all that tells a disabled button that is on
  //   from one that is off.
  const Theme theme = make_theme(hex(0xEAE8E3), steel);
  for (const State state : all_states) {
    const bool sunken = state == State::pressed || state == State::off_on;
    if (button_face(theme, state).sunken != sunken ||
        knob_face(theme, state).sunken) {
      return 2;
    }
  }
  if (!lane_face(theme, false).sunken || !field_face(theme, false).sunken ||
      tab_face(theme, true).sunken || tab_face(theme, false).sunken) {
    return 2;
  }

  // What is tested: shade() with colors and factors of the theme against what
  //   GTK made of them in the original, in blue and in green; with a gray, and
  //   with factors that leave the range.
  // Success criteria: the measured colors; a gray stays gray; white and black
  //   at the ends.
  // Why it matters: all edges and the whole window frame are made by it, for
  //   any accent the user has chosen.
  for (const Shade& check :
       {Shade{.color = 0xEAE8E3, .factor = 0.667F, .expected = 0xA39E90},
        Shade{.color = 0xBAB5AB, .factor = 1.2F, .expected = 0xDBD8D2},
        Shade{.color = 0x7590AE, .factor = 1.1F, .expected = 0x859FBB},
        Shade{.color = 0x7590AE, .factor = 0.4F, .expected = 0x343A40},
        Shade{.color = 0x4E9A06, .factor = 1.56F, .expected = 0x79FA00},
        Shade{.color = 0x4E9A06, .factor = 0.7F, .expected = 0x375C13},
        Shade{.color = 0x3C3C3C, .factor = 1.2F, .expected = 0x484848},
        Shade{.color = 0xEAE8E3, .factor = 9, .expected = 0xFFFFFF},
        Shade{.color = 0xEAE8E3, .factor = 0, .expected = 0x000000}}) {
    if (!is_near(shade(hex(check.color), check.factor), hex(check.expected))) {
      return 3;
    }
  }

  // What is tested: the colors of the frame of windows.
  // Success criteria: the measured ones.
  // Why it matters: the frame of the window with the focus is the largest blue
  //   surface of the look.
  if (!has_measured_frame(frame_colors(theme))) {
    return 4;
  }

  // What is tested: text_on() for the original's blue and a yellow.
  // Success criteria: white on the first, black on the second.
  // Why it matters: chosen rows have the accent as it is.
  if (text_on(steel) != white || text_on(hex(0xFFE000)) != black) {
    return 5;
  }

  // What is tested: mix() at both ends.
  // Success criteria: the first color and the second one.
  // Why it matters: the selection of text is a mixture; with the ends changed
  //   over it would have the full accent, on which the text cannot be read.
  if (mix(white, black, 0) != white || mix(white, black, 1) != black) {
    return 6;
  }
  return 0;
}
