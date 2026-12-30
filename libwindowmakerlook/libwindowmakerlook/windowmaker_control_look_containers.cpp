// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowmakerlook/private/windowmaker_colors.hpp>
#include <libwindowmakerlook/private/windowmaker_control_look.hpp>
#include <libwindowmakerlook/private/windowmaker_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

// The look Window Maker's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/windowmaker-look.md.

namespace windowmakerlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line, which lies in the bar
constexpr float page_top = line_width;
// from the edges of a tab to the dots of the focus, and from the page
constexpr float tab_focus = 13;
constexpr float tab_focus_down = 3;
// how far the sides of a tab lean outwards at each of its rows, from above
constexpr std::array<float, 16> tab_left{8, 7, 6, 5, 5, 4, 4, 4,
                                         3, 3, 2, 2, 2, 1, 1, 0};
constexpr std::array<float, 16> tab_right{8, 7, 6, 5, 5, 4, 4, 4,
                                          3, 3, 2, 2, 2, 1, 1, 0};
// at the end of its upper row a tab has the dark line, below it the black one
constexpr int tab_dark_rows = 3;

// --- Groups: the line, and room for the content ---
constexpr float group_inset = control_inset;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 16;
constexpr float scroll_bar_size = 20;

// The side of a tab at which its page lies.
Border page_side(Border side) {
  switch (side) {
    case Border::top:
      return Border::bottom;
    case Border::bottom:
      return Border::top;
    case Border::left:
      return Border::right;
    case Border::right:
      return Border::left;
  }
  return Border::bottom;
}

// The arrow in a button of a scroll bar: its color, and pixels between that and
// the button's
constexpr auto left_rows = std::to_array<std::string_view>(
    {"........a", "......a##", "....a####", "..a######", "a########",
     "..a######", "....a####", "......a##", "........a"});
constexpr auto right_rows = std::to_array<std::string_view>(
    {"a........", "##a......", "####a....", "######a..", "########a",
     "######a..", "####a....", "##a......", "a........"});
constexpr auto up_rows = std::to_array<std::string_view>(
    {"....a....", "....#....", "...a#a...", "...###...", "..a###a..",
     "..#####..", ".a#####a.", ".#######.", "a#######a"});
constexpr auto down_rows = std::to_array<std::string_view>(
    {"a#######a", ".#######.", ".a#####a.", "..#####..", "..a###a..",
     "...###...", "...a#a...", "....#....", "....a...."});

std::span<const std::string_view> arrow_rows(ArrowDirection direction) {
  switch (direction) {
    case ArrowDirection::left:
      return left_rows;
    case ArrowDirection::right:
      return right_rows;
    case ArrowDirection::up:
      return up_rows;
    default:
      return down_rows;
  }
}

// The handle of the scroll bar \a rect, which has a line on every side.
void draw_thumb(gfx::Canvas& canvas, const gfx::Rect& rect,
                const Theme& theme) {
  draw_box(canvas, rect, theme, Relief::raised, theme.paper);
  draw_dimple(canvas, rect, theme);
}

// A tab above its page: its sides lean outwards.
void draw_leaning_tab(DrawContext& context, const gfx::Rect& tab, bool chosen) {
  const Theme theme = theme_of(context.palette);
  const gfx::Color face = chosen ? theme.paper : theme.tab;
  const gfx::Color light = chosen ? theme.light : theme.tab_light;
  gfx::Canvas& canvas = context.canvas;
  const float row_height = tab.height() / static_cast<float>(tab_left.size());
  for (std::size_t row = 0; row < tab_left.size(); row++) {
    const auto index = static_cast<float>(row);
    const float y0 = tab.y0 + std::round(index * row_height);
    const float y1 = tab.y0 + std::round((index + 1) * row_height);
    const float x0 = tab.x0 + tab_left.at(row);
    const float x1 = tab.x1 - tab_right.at(row);
    if (x1 - x0 <= 2 * line_width) {
      continue;
    }
    fill(canvas, {x0, y0, x1, y1}, face);
    if (row == 0) {
      fill(canvas, {x0, y0, x1, y0 + line_width}, light);
    }
    fill(canvas, {x0, y0, x0 + line_width, y1}, light);
    fill(canvas, {x1 - line_width, y0, x1, y1},
         row < tab_dark_rows ? theme.shadow : line_color);
  }
}

// A tab at \a side of its page. Those beside or below it, which Window Maker
// does not have, are boxes.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, ControlStateFlags flags) {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const Border page = page_side(side);
  const BorderFlags open = ngui::look::all_borders & ~BorderFlags(page);
  const gfx::Rect tab = inset_sides(rect, page_top, page);
  if (side == Border::top) {
    draw_leaning_tab(context, tab, chosen);
  } else {
    draw_box(context.canvas, tab, theme, Relief::raised,
             chosen ? theme.paper : theme.tab, open);
  }
  if (chosen) {
    // the line of the page is open below it
    fill(context.canvas,
         side == Border::top ? rect : inset_sides(rect, line_width, open),
         theme.paper);
    if (side == Border::top) {
      draw_leaning_tab(context, tab, chosen);
    }
  }
  if (shows_focus(flags)) {
    const bool upright = side == Border::top || side == Border::bottom;
    draw_dotted(context.canvas,
                upright ? tab.inset_by_copy(tab_focus, tab_focus_down)
                        : tab.inset_by_copy(tab_focus_down, tab_focus_down),
                theme.ink);
  }
}

}  // namespace

// --- Progress bars ---

void WindowMakerControlLook::draw_status_bar(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             const gfx::Color& bar_color,
                                             float progress_position) const {
  // a sunk box, filled with a pattern of the application's color, and marks as
  // on a ruler
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  draw_box(canvas, bar, theme, Relief::sunk, theme.paper);
  const gfx::Rect inside =
      inset_sides(bar, field_inset, ngui::look::all_borders);
  const float end = std::min(progress_position, inside.x1);
  if (end > inside.x0) {
    constexpr float half = 0.5F;
    gfx::Rect done = inside;
    done.x1 = end;
    fill(canvas, done, mix(theme.paper, bar_color, half));
  }
  // as measured: a mark at every tenth, and a shorter one between two
  constexpr int parts = 20;
  constexpr float high = 6;
  constexpr float low = 3;
  constexpr float ends = 3;
  for (int i = 1; i <= parts; i++) {
    const float part = static_cast<float>(i) / parts;
    const float x =
        bar.x0 + std::ceil(line_width + ((bar.width() - ends) * part));
    fill(canvas,
         {x, inside.y1 - (i % 2 == 0 ? high : low), x + line_width, inside.y1},
         theme.shadow);
  }
  if (end > inside.x0 && end < inside.x1) {
    fill(canvas, {end, inside.y0, end + line_width, inside.y1}, line_color);
  }
}

// --- Tabs ---

void WindowMakerControlLook::draw_tab_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/,
    BorderStyle /*border_style*/, Border side) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.paper);
  // the edge of the page lies in the bar
  const Border page = page_side(side);
  gfx::Rect edge = rect;
  draw_lines(
      context.canvas, edge,
      side == Border::top || side == Border::left ? theme.light : line_color,
      page);
}

void WindowMakerControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void WindowMakerControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void WindowMakerControlLook::draw_tab_content_frame(DrawContext& context,
                                                    gfx::Rect& rect,
                                                    const gfx::Color& /*base*/,
                                                    BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Theme theme = theme_of(context.palette);
  fill(context.canvas,
       inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
       theme.paper);
  gfx::Rect edge = rect;
  draw_edge(context.canvas, edge, theme, Relief::raised, borders);
  rect = inset_sides(rect, field_inset, borders);
}

std::optional<gfx::Color> WindowMakerControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void WindowMakerControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         BorderStyle border_style,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Rect beside = inset_sides(rect, line_width, borders);
  draw_lines(context.canvas, rect, theme.shadow, borders);
  // a rule between controls, which has one side, is a dark line and a light one
  constexpr BorderFlags left = Border::left;
  constexpr BorderFlags top = Border::top;
  if (border_style == BorderStyle::fancy &&
      (borders == left || borders == top)) {
    draw_lines(context.canvas, beside, theme.light, borders);
  }
}

void WindowMakerControlLook::draw_raised_border(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags /*flags*/,
                                                BorderFlags borders) const {
  gfx::Rect edge = rect;
  draw_edge(context.canvas, edge, theme_of(context.palette), Relief::raised,
            borders);
  rect = inset_sides(rect, field_inset, borders);
}

void WindowMakerControlLook::draw_group_frame(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              BorderFlags borders) const {
  const gfx::Rect frame = rect;
  if (has_area(rect)) {
    draw_edge(context.canvas, rect, theme_of(context.palette), Relief::etched,
              borders);
  }
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(
      frame, borders == ngui::look::all_borders ? group_inset : 2 * line_width,
      borders);
}

void WindowMakerControlLook::draw_splitter(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& base,
                                           layout::Orientation /*orientation*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  draw_dimple(context.canvas, rect, theme_of(context.palette));
}

void WindowMakerControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const gfx::Rect frame = rect;
  draw_edge(context.canvas, rect, theme, Relief::sunk, borders);
  if (shows_focus(flags) && has_area(frame)) {
    // dots in the black line; a side without an edge has none either
    context.canvas.save();
    context.canvas.clip_rect(frame);
    draw_dotted(context.canvas,
                inset_sides(inset_sides(frame, line_width, borders),
                            -line_width, ngui::look::all_borders & ~borders),
                theme.light);
    context.canvas.restore();
  }
}

// --- Scroll bars ---

float WindowMakerControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool WindowMakerControlLook::has_scroll_bar_arrows() const { return true; }

void WindowMakerControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_box(context.canvas, rect, theme, Relief::trough, theme.groove);
  }
}

void WindowMakerControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void WindowMakerControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void WindowMakerControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  // with nothing to scroll there are no buttons
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  fill(canvas, rect, theme.paper);
  const gfx::Rect button = rect.inset_by_copy(line_width, line_width);
  const gfx::Color face = down ? theme.chosen : theme.paper;
  draw_box(canvas, button, theme, Relief::raised, face);
  const std::span<const std::string_view> rows = arrow_rows(direction);
  const gfx::Rect arrow =
      box_in(button, {static_cast<float>(rows.front().size()),
                      static_cast<float>(rows.size())});
  draw_pattern(canvas, arrow, rows, '#', down ? theme.shadow : theme.ink);
  draw_pattern(canvas, arrow, rows, 'a', theme.shadow);
}

void WindowMakerControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  if (!flags.has(ControlState::disabled) && has_area(rect)) {
    // it is the same under the mouse and held; a line at each of its sides is
    // that of the bar
    const bool upright = orientation == layout::Orientation::vertical;
    draw_thumb(
        context.canvas,
        rect.inset_by_copy(upright ? line_width : 0, upright ? 0 : line_width),
        theme_of(context.palette));
  }
}

}  // namespace windowmakerlook::details
