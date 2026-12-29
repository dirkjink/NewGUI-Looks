// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplan9look/private/plan9_colors.hpp>
#include <libplan9look/private/plan9_control_look.hpp>
#include <libplan9look/private/plan9_drawing.hpp>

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

// The look Plan 9's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/plan9-look.md.

namespace plan9look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs: boxes beside each other, this far from the ends of their area and
// from the bar's outer edge ---
constexpr float tab_gap = 2;

// --- Groups: the line, and room for the content ---
constexpr float group_inset = 3;

// --- Progress bars with their border, and scroll bars, which have none ---
constexpr float bar_height = 16;
constexpr float scroll_bar_size = 12;

// --- Splitters: the line between Acme's columns, and the box at its start ---
constexpr float splitter_line = 2;
constexpr float grip_length = 16;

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

// The button of a tab at \a side of its page: filled if \a selected, else with
// a border.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool selected) {
  const bool vertical = side == Border::left || side == Border::right;
  const BorderFlags ends = vertical ? BorderFlags(Border::top) | Border::bottom
                                    : BorderFlags(Border::left) | Border::right;
  gfx::Rect box = inset_sides(inset_sides(rect, tab_gap, ends), tab_gap, side);
  box = inset_sides(box, line_width, page_side(side));
  const Theme& theme = theme_of(context.palette);
  if (selected) {
    fill(context.canvas, box, theme.tab);
    return;
  }
  fill(context.canvas, box, theme.paper);
  draw_lines(context.canvas, box, theme.ink);
}

}  // namespace

// --- Progress bars ---

void Plan9ControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       const gfx::Color& bar_color,
                                       float progress_position) const {
  // a slider that is filled from its left end
  gfx::Rect bar = band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Theme& theme = theme_of(context.palette);
  fill(context.canvas, bar, theme.paper);
  draw_lines(context.canvas, bar, theme.ink);
  bar.x1 = std::min(progress_position, bar.x1);
  fill(context.canvas, bar, bar_color);
}

// --- Tabs ---

void Plan9ControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/,
                                      BorderStyle /*border_style*/,
                                      Border /*side*/) const {
  // a row of buttons; nothing separates them from the page
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

void Plan9ControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true);
}

void Plan9ControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false);
}

void Plan9ControlLook::draw_tab_content_frame(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  fill(context.canvas,
       inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
       theme_of(context.palette).paper);
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> Plan9ControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void Plan9ControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   BorderStyle border_style,
                                   ControlStateFlags flags,
                                   BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect, line_color(context.palette, flags),
               borders);
  }
}

void Plan9ControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          BorderFlags borders) const {
  // nothing is raised in Plan 9
  draw_lines(context.canvas, rect, line_color(context.palette, flags), borders);
}

void Plan9ControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        BorderFlags borders) const {
  gfx::Rect lines = rect;
  draw_lines(context.canvas, lines, theme_of(context.palette).ink, borders);
  // widgets::GroupBox as a separator draws one side
  rect = borders == ngui::look::all_borders
             ? rect.inset_by_copy(group_inset, group_inset)
             : lines;
}

void Plan9ControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& base,
                                     layout::Orientation orientation,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rect(rect, {.color = base});
  const Theme& theme = theme_of(context.palette);
  const bool upright = orientation == layout::Orientation::horizontal;
  fill(canvas,
       band_of(rect, splitter_line,
               upright ? layout::Orientation::vertical
                       : layout::Orientation::horizontal),
       theme.bar_line);
  // the box that pulls a column of Acme
  gfx::Rect grip = rect;
  if (upright) {
    grip.y1 = std::min(rect.y1, rect.y0 + grip_length);
  } else {
    grip.x1 = std::min(rect.x1, rect.x0 + grip_length);
  }
  fill(canvas, grip, theme.tag_line);
}

void Plan9ControlLook::draw_scroll_view_frame(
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

float Plan9ControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool Plan9ControlLook::has_scroll_bar_arrows() const { return false; }

void Plan9ControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // the whole bar; the thumb is drawn over it. With nothing to scroll the
  // thumb is as long as the bar.
  if (has_area(rect)) {
    const Theme& theme = theme_of(context.palette);
    fill(context.canvas, rect,
         flags.has(ControlState::disabled) ? theme.page : theme.trough);
  }
}

void Plan9ControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void Plan9ControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void Plan9ControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  // only where an application asks for one: Plan 9's scroll bars have none
  if (!has_area(rect)) {
    return;
  }
  const Theme& theme = theme_of(context.palette);
  const bool pressed = down && !flags.has(ControlState::disabled);
  const gfx::Color line = line_color(context.palette, flags);
  fill(context.canvas, rect, pressed ? theme.pressed : theme.paper);
  draw_lines(context.canvas, rect, line);
  draw_arrow(context.canvas, rect, direction, line,
             std::min(rect.width(), rect.height()) / 2);
}

void Plan9ControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             layout::Orientation orientation,
                                             KnobStyle /*knob_style*/) const {
  // as light as the page, whose shown part it is, with a line beside it
  const Theme& theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.page);
  draw_lines(context.canvas, rect, theme.trough,
             orientation == layout::Orientation::horizontal ? Border::top
                                                            : Border::left);
}

}  // namespace plan9look::details
