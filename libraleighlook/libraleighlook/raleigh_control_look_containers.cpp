// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libraleighlook/private/raleigh_colors.hpp>
#include <libraleighlook/private/raleigh_control_look.hpp>
#include <libraleighlook/private/raleigh_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Raleigh's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/raleigh-look.md.

namespace raleighlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line, which lies in the bar
constexpr float page_top = line_width;
// how much lower the tabs are that are not chosen
constexpr float tab_gap = 2;

// --- Groups: the double line, and room for the content ---
constexpr float group_inset = control_inset;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 20;
constexpr float scroll_bar_size = 16;
constexpr float scroll_arrow = 7;

constexpr BorderFlags upper_sides = BorderFlags(Border::left) | Border::top;
constexpr BorderFlags lower_sides = BorderFlags(Border::right) | Border::bottom;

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

// A line around a tab: light above and at the left, black below and at the
// right, without the pixels in the corners, and a dark one inside the black.
void draw_tab_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                   const Surface& surface, BorderFlags borders) {
  const auto inset = [&](Border side) {
    return borders.has(side) ? line_width : 0;
  };
  const float left = rect.x0 + inset(Border::left);
  const float right = rect.x1 - inset(Border::right);
  const float top = rect.y0 + inset(Border::top);
  const float bottom = rect.y1 - inset(Border::bottom);
  if (borders.has(Border::top)) {
    fill(canvas, {left, rect.y0, right, rect.y0 + line_width}, surface.light);
  }
  if (borders.has(Border::left)) {
    fill(canvas, {rect.x0, top, rect.x0 + line_width, bottom}, surface.light);
  }
  if (borders.has(Border::bottom)) {
    fill(canvas, {left, rect.y1 - line_width, right, rect.y1}, line_color);
  }
  if (borders.has(Border::right)) {
    fill(canvas, {rect.x1 - line_width, top, rect.x1, bottom}, line_color);
  }
  gfx::Rect inner{left, top, right, bottom};
  inner = inset_sides(inner, line_width, borders & upper_sides);
  draw_lines(canvas, inner, surface.dark, borders & lower_sides);
}

// A tab: a box that is open to its page, on whose line the others stand.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, ControlStateFlags flags) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const Border page = page_side(side);
  const BorderFlags open = ngui::look::all_borders & ~BorderFlags(page);
  // the chosen one replaces the page's edge
  const gfx::Rect tab =
      chosen ? rect
             : inset_sides(inset_sides(rect, tab_gap, side), page_top, page);
  const gfx::Color face = chosen ? theme.paper : theme.pressed;
  fill(canvas, inset_sides(tab, line_width, open), face);
  draw_tab_edge(canvas, tab, surface_of(face), open);
  if (chosen && page == Border::bottom) {
    // its right edge ends above the line of the page
    fill(canvas, {tab.x1 - field_inset, tab.y1 - line_width, tab.x1, tab.y1},
         face);
  }
  if (shows_focus(flags)) {
    draw_dotted(canvas, inset_sides(rect, focus_inset, ngui::look::all_borders),
                theme.ink);
  }
}

}  // namespace

// --- Progress bars ---

void RaleighControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         const gfx::Color& bar_color,
                                         float progress_position) const {
  // a groove, and in it, a pixel from its line, a box in the application's
  // color
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  draw_box(context.canvas, bar, surface_of(theme_of(context.palette).pressed),
           Relief::groove);
  gfx::Rect done = bar.inset_by_copy(field_inset, field_inset);
  done.x1 = std::min(progress_position, done.x1);
  draw_box(context.canvas, done, surface_of(bar_color));
}

// --- Tabs ---

void RaleighControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags /*borders*/,
                                        BorderStyle /*border_style*/,
                                        Border side) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.paper);
  // the edge of the page lies in the bar
  const Border page = page_side(side);
  const Surface surface = surface_of(theme.paper);
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge,
             upper_sides.has(side) ? surface.light : line_color, page);
}

void RaleighControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void RaleighControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void RaleighControlLook::draw_tab_content_frame(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Theme theme = theme_of(context.palette);
  fill(context.canvas,
       inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
       theme.paper);
  draw_raised_edge(context.canvas, rect, surface_of(theme.paper), borders);
  rect = inset_sides(rect, field_inset, borders);
}

std::optional<gfx::Color> RaleighControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void RaleighControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     BorderStyle border_style,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect,
               surface_of(theme_of(context.palette).paper).dark, borders);
  }
}

void RaleighControlLook::draw_raised_border(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags borders) const {
  draw_raised_edge(context.canvas, rect,
                   surface_of(theme_of(context.palette).paper), borders);
  rect = inset_sides(rect, field_inset, borders);
}

void RaleighControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          BorderFlags borders) const {
  const Theme theme = theme_of(context.palette);
  // a dark line, and a light one a pixel to the lower right
  const Surface surface = surface_of(theme.paper);
  if (has_area(rect)) {
    gfx::Rect line = rect;
    draw_lines(context.canvas, line, surface.light, borders & lower_sides);
    line = inset_sides(rect, line_width, borders);
    draw_lines(context.canvas, line, surface.light, borders & upper_sides);
    line = inset_sides(rect, line_width, borders & lower_sides);
    draw_lines(context.canvas, line, surface.dark, borders);
  }
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(
      rect, borders == ngui::look::all_borders ? group_inset : line_width,
      borders);
}

void RaleighControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& base,
                                       layout::Orientation orientation,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  draw_dots(context.canvas, rect, surface_of(theme_of(context.palette).paper),
            orientation == layout::Orientation::horizontal
                ? layout::Orientation::vertical
                : layout::Orientation::horizontal);
}

void RaleighControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // the content begins beside the lines, so that the focus cannot make them
  // wider: the inner one gets the accent
  const Theme theme = theme_of(context.palette);
  const gfx::Color inner = shows_focus(flags) ? theme.chosen : line_color;
  draw_sunk_edge(context.canvas, rect, surface_of(theme.paper), theme.paper,
                 inner, borders);
  rect = inset_sides(rect, field_inset, borders);
}

// --- Scroll bars ---

namespace {

// Where the arrow of a scroll bar's button \a rect lies: between its edges, the
// ones that point to the upper left a pixel nearer to them.
gfx::Rect arrow_area(const gfx::Rect& rect, ArrowDirection direction) {
  gfx::Rect area{rect.x0 + line_width, rect.y0 + line_width,
                 rect.x1 - (2 * line_width), rect.y1 - (2 * line_width)};
  if (direction == ArrowDirection::down) {
    area = area.offset_by_copy(0, line_width);
  } else if (direction == ArrowDirection::right) {
    area = area.offset_by_copy(line_width, 0);
  }
  return area;
}

}  // namespace

float RaleighControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool RaleighControlLook::has_scroll_bar_arrows() const { return true; }

void RaleighControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_box(context.canvas, rect, surface_of(theme.pressed), Relief::groove);
  if (flags.has(ControlState::disabled)) {
    // with nothing to scroll the thumb takes the whole bar
    draw_box(context.canvas, rect.inset_by_copy(line_width, line_width),
             surface_of(theme.paper));
  }
}

void RaleighControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void RaleighControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void RaleighControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // The buttons stay black while there is nothing to scroll.
  const Theme theme = theme_of(context.palette);
  const bool enabled = !flags.has(ControlState::disabled);
  gfx::Color face = theme.paper;
  if (enabled && down) {
    face = theme.pressed;
  } else if (enabled && flags.has(ControlState::hover)) {
    face = theme.hover;
  }
  draw_box(context.canvas, rect, surface_of(face),
           enabled && down ? Relief::sunk : Relief::raised);
  draw_arrow(context.canvas, arrow_area(rect, direction), direction, theme.ink,
             scroll_arrow);
}

void RaleighControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/,
    KnobStyle /*knob_style*/) const {
  if (!flags.has(ControlState::disabled) && has_area(rect)) {
    // held it stays as it is under the mouse
    const Theme theme = theme_of(context.palette);
    const bool hot = flags.has_any(ControlState::hover | ControlState::clicked |
                                   ControlState::activated);
    draw_box(context.canvas, rect, surface_of(hot ? theme.hover : theme.paper));
  }
}

}  // namespace raleighlook::details
