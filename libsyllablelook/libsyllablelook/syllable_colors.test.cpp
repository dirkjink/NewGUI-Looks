// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsyllablelook/private/syllable_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

using namespace syllablelook::details;
using ngui::gfx::Color;

namespace {

bool is_readable(const Color& text, const Color& below) {
  constexpr float readable = 0.3F;
  return std::fabs(brightness(text) - brightness(below)) >= readable;
}

// Whether a raised surface is lit from above and a sunken one is not.
bool is_lit_from_above(const Theme& theme) {
  const Face raised = raised_face(theme, theme.paper);
  const Face sunken = sunken_face(theme, theme.field);
  const Face page = page_face(theme);
  return brightness(raised.inner_first) > brightness(raised.inner_last) &&
         brightness(sunken.inner_first) < brightness(sunken.inner_last) &&
         brightness(page.inner_first) > brightness(page.inner_last) &&
         brightness(page.outer_first) > brightness(page.outer_last);
}

bool is_readable_everywhere(const Theme& theme) {
  return std::ranges::all_of(
      std::array{theme.paper, theme.menu, theme.column, theme.field,
                 theme.list},
      [&theme](const Color& below) { return is_readable(theme.ink, below); });
}

bool is_valid(const Run& run) {
  return run.from.is_valid() && run.before.is_valid() && run.after.is_valid() &&
         run.to.is_valid();
}

bool is_valid(const ButtonColors& colors) {
  return is_valid(colors.sides) && is_valid(colors.inner_sides) &&
         std::ranges::all_of(
             std::array{colors.top, colors.bottom, colors.inner_top,
                        colors.inner_bottom, colors.corner, colors.corner_below,
                        colors.first, colors.last, colors.sign},
             [](const Color& color) { return color.is_valid(); });
}

bool is_valid(const FrameColors& colors) {
  return is_valid(colors.button) && is_valid(colors.held) &&
         std::ranges::all_of(
             std::array{colors.line, colors.light, colors.shadow, colors.first,
                        colors.last, colors.side, colors.content},
             [](const Color& color) { return color.is_valid(); });
}

bool is_near(const Color& color, const Color& expected) {
  constexpr float step = 1.1F / 255;
  return std::fabs(color.r - expected.r) <= step &&
         std::fabs(color.g - expected.g) <= step &&
         std::fabs(color.b - expected.b) <= step;
}

}  // namespace

int main() {
  // What is tested: the surfaces and the text of light and dark windows.
  // Success criteria: a raised surface is lighter above than below, a sunken
  //   one darker; the text can be read on windows, menus, titles of columns,
  //   fields and lists.
  // Why it matters: with its lines changed over, a button at rest would look
  //   pressed.
  for (const std::uint32_t paper : {0xD3D3D3U, 0x3A3A3AU}) {
    const Theme theme = make_theme(hex(paper));
    if (theme.dark == is_light(hex(paper)) || !is_lit_from_above(theme) ||
        !is_readable_everywhere(theme)) {
      return 1;
    }
  }

  // What is tested: focused_frame() for the original's blue, for black, white
  //   and a green, and plain_frame() in light and dark windows.
  // Success criteria: the measured colors for the blue; valid ones for all; the
  //   side of the frame is the accent itself; what is held looks alike with and
  //   without the focus, as measured; a dark window's frame is darker.
  // Why it matters: an accent can be any color; what has an invalid one is not
  //   drawn at all.
  const FrameColors blue = focused_frame(frame_blue);
  if (blue.first != hex(0x224990) || blue.last != hex(0x4E75BC) ||
      blue.side != frame_blue) {
    return 2;
  }
  for (const std::uint32_t accent : {0x000000U, 0xFFFFFFU, 0x4E9A06U}) {
    const FrameColors colors = focused_frame(hex(accent));
    if (!is_valid(colors) || !is_near(colors.side, hex(accent))) {
      return 2;
    }
  }
  const FrameColors light = plain_frame(make_theme(hex(0xD3D3D3)), frame_blue);
  const FrameColors dark = plain_frame(make_theme(hex(0x3A3A3A)), frame_blue);
  if (!is_valid(light) || !is_valid(dark) || light.side != hex(0xBFBFBF) ||
      light.held.first != blue.held.first ||
      brightness(dark.side) >= brightness(light.side)) {
    return 2;
  }

  // What is tested: text_on() for the two blues of chosen things, that of the
  //   frame and a yellow.
  // Success criteria: as measured black on the first two and white on the
  //   third; black on yellow.
  // Why it matters: chosen rows have the accent as it is.
  if (text_on(menu_blue) != black || text_on(row_blue) != black ||
      text_on(frame_blue) != white || text_on(hex(0xFFE000)) != black) {
    return 3;
  }

  // What is tested: pale() for the original's blue and for a dark red.
  // Success criteria: the measured color of chosen rows; a red on which black
  //   text can be read.
  // Why it matters: rows and progress bars follow the accent by it.
  if (pale(menu_blue) != row_blue ||
      !is_readable(text_on(pale(hex(0x800000))), pale(hex(0x800000)))) {
    return 4;
  }

  // What is tested: mix() at both ends.
  // Success criteria: the first color and the second one.
  // Why it matters: the frame's colors are mixtures; with the ends changed over
  //   its lines would be lighter than its surface.
  if (mix(white, black, 0) != white || mix(white, black, 1) != black) {
    return 5;
  }
  return 0;
}
