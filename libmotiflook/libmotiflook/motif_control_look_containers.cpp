// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmotiflook/private/motif_colors.hpp>
#include <libmotiflook/private/motif_control_look.hpp>
#include <libmotiflook/private/motif_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <span>

// The look Motif's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/motif-look.md.

namespace motiflook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// their lines and those of their page, and how far their corners are cut off
constexpr float tab_line = 2;
constexpr float tab_corner = 7;

// --- Groups: the two lines, and a pixel, on which NewGUI lets the content
// begin ---
constexpr float group_inset = 3;

// --- Progress bars and scroll bars ---
constexpr float progress_height = 15;
constexpr float bar_width = 13;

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

// The edge of a tab or a page at \a side: light falls from the upper left.
gfx::Color edge_color(const Shades& shades, Border side) {
  return side == Border::top || side == Border::left ? shades.light
                                                     : shades.dark;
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

// A tab at \a side of its page: lines on three sides with two corners cut off.
void draw_tab(gfx::Canvas& canvas, const gfx::Rect& tab, Border side,
              const Shades& shades) {
  constexpr float half = tab_line / 2;
  const bool vertical = side == Border::left || side == Border::right;
  const float length = vertical ? tab.height() : tab.width();
  const float depth = vertical ? tab.width() : tab.height();
  const float corner = std::min({tab_corner, length / 2, depth});
  if (!has_area(tab) || !(corner > half)) {
    return;
  }
  // a point by its distance from the tab's begin and from its outer edge
  const auto at = [&](float along, float deep) -> gfx::Point {
    switch (side) {
      case Border::top:
        return {tab.x0 + along, tab.y0 + deep};
      case Border::bottom:
        return {tab.x0 + along, tab.y1 - deep};
      case Border::left:
        return {tab.x0 + deep, tab.y0 + along};
      case Border::right:
        return {tab.x1 - deep, tab.y0 + along};
    }
    return {tab.x0 + along, tab.y0 + deep};
  };
  const auto first = std::to_array<gfx::Point>(
      {at(half, depth), at(half, corner), at(corner, half)});
  const auto outer =
      std::to_array<gfx::Point>({at(corner, half), at(length - corner, half)});
  const auto last = std::to_array<gfx::Point>({at(length - corner, half),
                                               at(length - half, corner),
                                               at(length - half, depth)});
  const auto draw = [&](std::span<const gfx::Point> points,
                        const gfx::Color& color) {
    canvas.stroke_polyline(points, false,
                           {.color = color, .stroke_width = tab_line});
  };
  draw(first, shades.light);
  draw(last, shades.dark);
  draw(outer, edge_color(shades, side));
}

}  // namespace

// --- Progress bars ---

void MotifControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       const gfx::Color& bar_color,
                                       float progress_position) const {
  gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = panel_shades(context.palette);
  draw_surface(canvas, bar, shades, Relief::sunken, shades.surface);
  bar.x1 = std::min(progress_position, bar.x1);
  fill(canvas, bar, bar_color);
}

// --- Tabs ---

void MotifControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/,
                                      BorderStyle /*border_style*/,
                                      Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // the edge of the page lies in the bar's last rows
  const Shades shades = panel_shades(context.palette);
  const Border page = page_side(side);
  fill(context.canvas, rect, shades.surface);
  fill(context.canvas, strip_of(rect, page, tab_line),
       edge_color(shades, side));
}

void MotifControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (!has_area(rect)) {
    return;
  }
  // open to its page
  const Shades shades = panel_shades(context.palette);
  fill(context.canvas, rect, shades.surface);
  draw_tab(context.canvas, rect, side, shades);
}

void MotifControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context.canvas, inset_sides(rect, tab_line, page_side(side)), side,
           panel_shades(context.palette));
}

void MotifControlLook::draw_tab_content_frame(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              BorderFlags borders) const {
  const Shades shades = panel_shades(context.palette);
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    const gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    fill(context.canvas, below, shades.surface);
    gfx::Rect edge = below;
    draw_edge(context.canvas, edge, shades, Relief::raised, borders);
    draw_edge(context.canvas, edge, shades, Relief::raised, borders);
  }
  rect = inset_sides(rect, tab_line, borders);
}

std::optional<gfx::Color> MotifControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void MotifControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   BorderStyle border_style,
                                   ControlStateFlags /*flags*/,
                                   BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  // around an area its edge is sunk; one side alone separates two areas
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, shades.dark, borders);
    return;
  }
  draw_edge(context.canvas, rect, shades, Relief::sunken);
}

void MotifControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags /*flags*/,
                                          BorderFlags borders) const {
  draw_edge(context.canvas, rect, panel_shades(context.palette), Relief::raised,
            borders);
}

void MotifControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        BorderFlags borders) const {
  const Shades shades = panel_shades(context.palette);
  // widgets::GroupBox as a separator draws one side
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, shades.dark, borders);
    return;
  }
  gfx::Rect lines = rect;
  draw_etched(context.canvas, lines, shades);
  rect = rect.inset_by_copy(group_inset, group_inset);
}

void MotifControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& base,
                                     layout::Orientation orientation,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rect(rect, {.color = base});
  // a line across the split view's direction, with the light beside it
  const auto [surface, light, line, select] = panel_shades(context.palette);
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    fill(canvas, {x, rect.y0, x + line_width, rect.y1}, line);
    fill(canvas, {x + line_width, rect.y0, x + (2 * line_width), rect.y1},
         light);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    fill(canvas, {rect.x0, y, rect.x1, y + line_width}, line);
    fill(canvas, {rect.x0, y + line_width, rect.x1, y + (2 * line_width)},
         light);
  }
}

void MotifControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // the content begins beside the line: the focus takes its place
  if (shows_focus(flags)) {
    draw_lines(context.canvas, rect, accent_of(context.palette), borders);
    return;
  }
  draw_edge(context.canvas, rect, field_shades(context.palette), Relief::sunken,
            borders);
}

// --- Scroll bars ---

float MotifControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool MotifControlLook::has_scroll_bar_arrows() const { return true; }

void MotifControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (has_area(rect)) {
    const Shades shades = panel_shades(context.palette);
    // with nothing to scroll Motif's thumb fills the groove
    draw_surface(
        context.canvas, rect, shades, Relief::sunken,
        flags.has(ControlState::disabled) ? shades.surface : shades.select);
  }
}

void MotifControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void MotifControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void MotifControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  // an arrow alone, which is a surface with an edge
  const gfx::Rect box = rect.inset_by_copy(line_width, line_width);
  if (!has_area(rect) || !has_area(box)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = panel_shades(context.palette);
  const float side = std::min(box.width(), box.height());
  draw_arrow(canvas, box, direction, shades.surface, side);
  const bool pressed = down && !flags.has(ControlState::disabled);
  draw_edged_arrow(canvas, box, direction, shades,
                   pressed ? Relief::sunken : Relief::raised, side);
}

void MotifControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             layout::Orientation orientation,
                                             KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // inside the edge of the groove
  const bool horizontal = orientation == layout::Orientation::horizontal;
  gfx::Rect body = rect.inset_by_copy(horizontal ? 0 : line_width,
                                      horizontal ? line_width : 0);
  if (has_area(body)) {
    const Shades shades = panel_shades(context.palette);
    draw_surface(context.canvas, body, shades, Relief::raised, shades.surface);
  }
}

}  // namespace motiflook::details
