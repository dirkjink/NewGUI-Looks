// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde2look/private/kde2_colors.hpp>
#include <libkde2look/private/kde2_control_look.hpp>
#include <libkde2look/private/kde2_drawing.hpp>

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

// The look KDE 2's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/kde2-look.md.

namespace kde2look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line, which lies in the bar
constexpr float page_top = line_width;
// how much lower the tabs are that are not chosen
constexpr float tab_gap = 1;
// how far the upper left corner of a tab is cut off
constexpr float tab_corner = 4;

// --- Groups: the double line, and room for the content ---
constexpr float group_inset = control_inset;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 23;
constexpr float scroll_bar_size = 16;
constexpr float scroll_arrow = 8;

// --- The blocks in a progress bar ---
constexpr float block_width = 7;
constexpr float block_step = 9;
constexpr float block_height = 13;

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
  if (!has_area(tab)) {
    return;
  }
  // at the lit sides of a page the others are dark and have one line, at the
  // other sides they differ from the chosen one by their place only
  const bool pale = chosen || lower_sides.has(side);
  const gfx::Color face = pale ? theme.paper : theme.mid;
  const gfx::Rect inside = inset_sides(tab, line_width, open);
  canvas.save();
  const bool cut = side == Border::top && tab.width() > 2 * tab_corner &&
                   tab.height() > 2 * tab_corner;
  if (cut) {
    // the upper left corner is cut off
    for (int row = 0; row < static_cast<int>(tab_corner); row++) {
      const auto step = static_cast<float>(row);
      canvas.clip_out_rect({tab.x0, tab.y0 + step, tab.x0 + tab_corner - step,
                            tab.y0 + step + line_width});
    }
  }
  fill(canvas, inside, face);
  if (pale) {
    draw_edge(canvas, tab, theme.light,
              lower_sides.has(side) ? line_color : theme.edge, open);
    draw_edge(canvas, inside, theme.midlight,
              lower_sides.has(side) ? theme.edge : theme.mid, open);
  } else {
    draw_outline(canvas, tab, theme.edge, open);
    draw_edge(canvas, inside, theme.midlight, theme.mid, open);
  }
  if (cut) {
    const gfx::Color line = pale ? theme.light : theme.edge;
    for (int row = 1; row < static_cast<int>(tab_corner); row++) {
      const auto step = static_cast<float>(row);
      const float x = tab.x0 + tab_corner - step;
      const float y = tab.y0 + step;
      fill(canvas, {x, y, x + line_width, y + line_width}, line);
      fill(canvas, {x + line_width, y, x + (2 * line_width), y + line_width},
           theme.midlight);
    }
  }
  canvas.restore();
  if (shows_focus(flags)) {
    draw_dotted(canvas, inset_sides(rect, focus_inset, ngui::look::all_borders),
                theme.ink);
  }
}

}  // namespace

// --- Progress bars ---

void Kde2ControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      const gfx::Color& bar_color,
                                      float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, bar, theme.paper);
  draw_edge(context.canvas, bar, theme.edge, theme.light);
  // blocks in the application's color, each of them whole
  const gfx::Rect inside = bar.inset_by_copy(field_inset, field_inset);
  const gfx::Rect row =
      band_of(inside, block_height, layout::Orientation::horizontal);
  const float end = std::min(progress_position, inside.x1);
  if (!has_area(row) || !(end > row.x0)) {
    return;
  }
  // a view's width is not bounded, a screen's is
  constexpr float most = 4096;
  const int blocks = static_cast<int>(std::min(
      std::floor((end - row.x0 + block_step - block_width) / block_step),
      most));
  for (int i = 0; i < blocks; i++) {
    const float x = row.x0 + (static_cast<float>(i) * block_step);
    fill(context.canvas, {x, row.y0, x + block_width, row.y1}, bar_color);
  }
}

// --- Tabs ---

void Kde2ControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge,
             upper_sides.has(side) ? theme.light : line_color, page);
}

void Kde2ControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void Kde2ControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void Kde2ControlLook::draw_tab_content_frame(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Theme theme = theme_of(context.palette);
  fill(context.canvas,
       inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
       theme.paper);
  draw_raised_edge(context.canvas, rect, theme, false, borders);
  rect = inset_sides(rect, field_inset, borders);
}

std::optional<gfx::Color> Kde2ControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void Kde2ControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  BorderStyle border_style,
                                  ControlStateFlags /*flags*/,
                                  BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect, theme_of(context.palette).edge, borders);
  }
}

void Kde2ControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags borders) const {
  draw_raised_edge(context.canvas, rect, theme_of(context.palette), false,
                   borders);
  rect = inset_sides(rect, field_inset, borders);
}

void Kde2ControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       BorderFlags borders) const {
  const Theme theme = theme_of(context.palette);
  // a dark line, and a light one a pixel to the lower right
  if (has_area(rect)) {
    gfx::Rect line = rect;
    draw_lines(context.canvas, line, theme.light, borders & lower_sides);
    line = inset_sides(rect, line_width, borders);
    draw_lines(context.canvas, line, theme.light, borders & upper_sides);
    line = inset_sides(rect, line_width, borders & lower_sides);
    draw_lines(context.canvas, line, theme.edge, borders);
  }
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(
      rect, borders == ngui::look::all_borders ? group_inset : line_width,
      borders);
}

void Kde2ControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& base,
                                    layout::Orientation orientation,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // a small raised box from end to end; what is thinner is flat
  constexpr float least = 6;
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, rect, base);
  const bool upright = orientation == layout::Orientation::horizontal;
  if ((upright ? rect.width() : rect.height()) < least) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_outline(canvas, rect, theme.edge);
  gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  draw_edge(canvas, inside, theme.light, theme.mid);
  inside = inside.inset_by_copy(line_width, line_width);
  draw_lines(canvas, inside, theme.midlight, upper_sides);
}

void Kde2ControlLook::draw_scroll_view_frame(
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
  const gfx::Color inner = shows_focus(flags) ? theme.chosen : theme.edge;
  draw_sunk_edge(context.canvas, rect, theme, inner, borders);
  rect = inset_sides(rect, field_inset, borders);
}

// --- Scroll bars ---

namespace {

// Draws a button or the thumb of a scroll bar in \a rect, whose line lies on
// that of the bar.
void draw_part(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
               bool held, float length, layout::Orientation gradient) {
  constexpr float first = 2;
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, theme.edge);
  fill_gradient(canvas, inside.inset_by_copy(line_width, line_width), theme,
                length, first, gradient);
  draw_full_edge(canvas, inside, held ? theme.mid : theme.light,
                 held ? theme.light : theme.mid);
}

// The whole thumb with its grooves; \a rect lies within the line of the bar.
void draw_scroll_thumb(gfx::Canvas& canvas, const gfx::Rect& rect,
                       const Theme& theme, bool held,
                       layout::Orientation orientation) {
  const bool upright = orientation == layout::Orientation::vertical;
  const gfx::Rect thumb = upright ? rect.inset_by_copy(-line_width, 0)
                                  : rect.inset_by_copy(0, -line_width);
  draw_part(canvas, thumb, theme, held,
            upright ? middle_gradient : short_gradient,
            upright ? layout::Orientation::horizontal
                    : layout::Orientation::vertical);
  constexpr float grip_inset = 3;
  // they stay as they are when it is held
  draw_grip(canvas, thumb, theme.light, theme.mid, grip_inset, orientation);
}

}  // namespace

float Kde2ControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool Kde2ControlLook::has_scroll_bar_arrows() const { return true; }

void Kde2ControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  // the darker end of a gradient that begins outside
  constexpr float first = 21;
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, theme.edge);
  fill_gradient(context.canvas, inside, theme, middle_gradient, first,
                orientation == layout::Orientation::vertical
                    ? layout::Orientation::horizontal
                    : layout::Orientation::vertical);
  if (flags.has(ControlState::disabled)) {
    // with nothing to scroll the thumb takes the whole bar
    const bool upright = orientation == layout::Orientation::vertical;
    draw_scroll_thumb(context.canvas,
                      upright ? rect.inset_by_copy(line_width, 0)
                              : rect.inset_by_copy(0, line_width),
                      theme, false, orientation);
  }
}

void Kde2ControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void Kde2ControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void Kde2ControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // the mouse alone changes nothing
  const Theme theme = theme_of(context.palette);
  const bool enabled = !flags.has(ControlState::disabled);
  const gfx::Rect button = rect.inset_by_copy(-line_width, -line_width);
  draw_part(context.canvas, button, theme, enabled && down, middle_gradient,
            layout::Orientation::horizontal);
  draw_arrow(context.canvas, button, direction, enabled ? theme.ink : theme.mid,
             scroll_arrow, true);
}

void Kde2ControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            layout::Orientation orientation,
                                            KnobStyle /*knob_style*/) const {
  if (!flags.has(ControlState::disabled) && has_area(rect)) {
    const bool held =
        flags.has_any(ControlState::clicked | ControlState::activated);
    draw_scroll_thumb(context.canvas, rect, theme_of(context.palette), held,
                      orientation);
  }
}

}  // namespace kde2look::details
