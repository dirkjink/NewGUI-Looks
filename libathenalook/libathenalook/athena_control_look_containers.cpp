// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libathenalook/private/athena_control_look.hpp>
#include <libathenalook/private/athena_drawing.hpp>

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

// The look Athena's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/athena-look.md.

namespace athenalook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs: boxes beside each other, this far from the ends of their area and
// from the bar's outer edge ---
constexpr float tab_gap = 2;

// --- Groups: the line, and room for the content ---
constexpr float group_inset = 3;

// --- Progress bars and scroll bars, with their border ---
constexpr float bar_width = 16;
// between the border of a bar and what fills it
constexpr float bar_gap = 1;

// --- The grip on a splitter, and its distance from the end ---
constexpr float grip_size = 8;
constexpr float grip_distance = 10;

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

// The part of \a rect whose distance from \a side is at most \a thickness.
gfx::Rect strip_of(const gfx::Rect& rect, Border side, float thickness) {
  switch (side) {
    case Border::top:
      return {rect.x0, rect.y0, rect.x1,
              std::min(rect.y0 + thickness, rect.y1)};
    case Border::bottom:
      return {rect.x0, std::max(rect.y1 - thickness, rect.y0), rect.x1,
              rect.y1};
    case Border::left:
      return {rect.x0, rect.y0, std::min(rect.x0 + thickness, rect.x1),
              rect.y1};
    case Border::right:
      return {std::max(rect.x1 - thickness, rect.x0), rect.y0, rect.x1,
              rect.y1};
  }
  return rect;
}

// The box of a tab at \a side of its page: a label with a border, open to the
// page if \a selected, else a little lower.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool selected) {
  const Border page = page_side(side);
  BorderFlags lines = ngui::look::all_borders;
  lines &= ~BorderFlags(page);
  const bool vertical = side == Border::left || side == Border::right;
  const BorderFlags ends = vertical ? BorderFlags(Border::top) | Border::bottom
                                    : BorderFlags(Border::left) | Border::right;
  gfx::Rect box = inset_sides(rect, tab_gap, ends);
  if (!selected) {
    box = inset_sides(inset_sides(box, tab_gap, side), line_width, page);
  }
  const Inks inks = inks_of(context.palette);
  fill(context.canvas, box, inks.paper);
  draw_lines(context.canvas, box, inks.ink, lines);
}

}  // namespace

// --- Progress bars ---

void AthenaControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        const gfx::Color& bar_color,
                                        float progress_position) const {
  // a scroll bar whose thumb begins at the left
  gfx::Rect bar = band_of(rect, bar_width, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Inks inks = inks_of(context.palette);
  fill(context.canvas, bar, inks.paper);
  draw_lines(context.canvas, bar, inks.ink);
  bar = bar.inset_by_copy(bar_gap, bar_gap);
  bar.x1 = std::min(progress_position, bar.x1);
  fill(context.canvas, bar, bar_color);
}

// --- Tabs ---

void AthenaControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/,
                                       BorderStyle /*border_style*/,
                                       Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // the border of the page lies in the bar's last row
  const Inks inks = inks_of(context.palette);
  fill(context.canvas, rect, inks.paper);
  fill(context.canvas, strip_of(rect, page_side(side), line_width), inks.ink);
}

void AthenaControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true);
}

void AthenaControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false);
}

void AthenaControlLook::draw_tab_content_frame(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               BorderFlags borders) const {
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    const Inks inks = inks_of(context.palette);
    gfx::Rect page =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    fill(context.canvas, page, inks.paper);
    draw_lines(context.canvas, page, inks.ink, borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> AthenaControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void AthenaControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    BorderStyle border_style,
                                    ControlStateFlags flags,
                                    BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect, line_color(context.palette, flags),
               borders);
  }
}

void AthenaControlLook::draw_raised_border(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags,
                                           BorderFlags borders) const {
  // nothing is raised in Athena
  draw_lines(context.canvas, rect, line_color(context.palette, flags), borders);
}

void AthenaControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         BorderFlags borders) const {
  gfx::Rect lines = rect;
  draw_lines(context.canvas, lines, inks_of(context.palette).ink, borders);
  // widgets::GroupBox as a separator draws one side
  rect = borders == ngui::look::all_borders
             ? rect.inset_by_copy(group_inset, group_inset)
             : lines;
}

void AthenaControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& base,
                                      layout::Orientation orientation,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rect(rect, {.color = base});
  // a line across the split view's direction, with a black square to pull it by
  // near its end
  const gfx::Color ink = inks_of(context.palette).ink;
  const float grip = std::min({grip_size, rect.width(), rect.height()});
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    fill(canvas, {x, rect.y0, x + line_width, rect.y1}, ink);
    const float y = std::max(rect.y0, rect.y1 - grip_distance - grip);
    fill(canvas, box_in({rect.x0, y, rect.x1, y + grip}, {grip, grip}), ink);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    fill(canvas, {rect.x0, y, rect.x1, y + line_width}, ink);
    const float x = std::max(rect.x0, rect.x1 - grip_distance - grip);
    fill(canvas, box_in({x, rect.y0, x + grip, rect.y1}, {grip, grip}), ink);
  }
}

void AthenaControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // The content begins beside the line, so that the focus cannot make it wider:
  // it gets the accent.
  draw_lines(context.canvas, rect,
             shows_focus(flags) ? accent_of(context.palette)
                                : line_color(context.palette, flags),
             borders);
}

// --- Scroll bars ---

float AthenaControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool AthenaControlLook::has_scroll_bar_arrows() const { return false; }

void AthenaControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // the whole bar; the thumb is drawn over it
  if (has_area(rect)) {
    fill(context.canvas, rect, inks_of(context.palette).paper);
    draw_lines(context.canvas, rect, line_color(context.palette, flags));
  }
}

void AthenaControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void AthenaControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void AthenaControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  // only where an application asks for one: Athena's scroll bars have none
  if (!has_area(rect)) {
    return;
  }
  const Inks inks = inks_of(context.palette);
  const bool pressed = down && !flags.has(ControlState::disabled);
  const gfx::Color line = line_color(context.palette, flags);
  fill(context.canvas, rect, pressed ? line : inks.paper);
  draw_lines(context.canvas, rect, line);
  draw_arrow(context.canvas, rect, direction, pressed ? inks.paper : line,
             std::min(rect.width(), rect.height()) / 2);
}

void AthenaControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              layout::Orientation orientation,
                                              KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // inside the border, a pixel from it
  constexpr float inset = line_width + bar_gap;
  const bool horizontal = orientation == layout::Orientation::horizontal;
  fill(context.canvas,
       rect.inset_by_copy(horizontal ? 0 : inset, horizontal ? inset : 0),
       inks_of(context.palette).gray);
}

}  // namespace athenalook::details
