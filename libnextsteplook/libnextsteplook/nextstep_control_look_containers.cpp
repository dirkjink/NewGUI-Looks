// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnextsteplook/private/nextstep_colors.hpp>
#include <libnextsteplook/private/nextstep_control_look.hpp>
#include <libnextsteplook/private/nextstep_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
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

// The look NeXTSTEP's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/nextstep-look.md.

namespace nextsteplook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs: how far their sides lean ---
constexpr float tab_slant = 8;

// --- Groups: the two lines, and a pixel, on which NewGUI lets the content
// begin ---
constexpr float group_inset = 3;

// --- Progress bars and scroll bars ---
constexpr float progress_height = 18;
// the buttons and the thumb of 16, and a pixel on either side
constexpr float bar_width = 18;
constexpr float dimple = 5;
constexpr float scroll_arrow = 9;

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

// The lines of a page's edge at \a side: white where light falls, elsewhere a
// dark one inside a black one.
void draw_page_edge(gfx::Canvas& canvas, const gfx::Rect& rect, Border side) {
  if (side == Border::top || side == Border::left) {
    fill(canvas, strip_of(rect, side, line_width), white);
    return;
  }
  fill(canvas, strip_of(rect, side, 2 * line_width), dark_gray);
  fill(canvas, strip_of(rect, side, line_width), black);
}

// A tab at \a side of its page: a surface whose sides lean towards each other.
void draw_tab(gfx::Canvas& canvas, const gfx::Rect& tab, Border side) {
  constexpr float half = line_width / 2;
  const bool vertical = side == Border::left || side == Border::right;
  const float length = vertical ? tab.height() : tab.width();
  const float depth = vertical ? tab.width() : tab.height();
  const float slant = std::min(tab_slant, length / 3);
  if (!has_area(tab) || !(slant > 2 * line_width) || !(depth > line_width)) {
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
  const auto draw = [&](gfx::Point from, gfx::Point to,
                        const gfx::Color& color) {
    const auto line = std::to_array<gfx::Point>({from, to});
    canvas.stroke_polyline(line, false,
                           {.color = color, .stroke_width = line_width});
  };
  // the side in the shade is two lines, as a button's
  draw(at(length - slant - line_width, half),
       at(length - half - line_width, depth), dark_gray);
  draw(at(length - slant, half), at(length - half, depth), black);
  draw(at(half, depth), at(slant, half), white);
  const bool lit = side == Border::top || side == Border::left;
  if (!lit) {
    draw(at(slant, half + line_width), at(length - slant, half + line_width),
         dark_gray);
  }
  draw(at(slant, half), at(length - slant, half), lit ? white : black);
}

}  // namespace

// --- Progress bars ---

void NextstepControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          const gfx::Color& bar_color,
                                          float progress_position) const {
  gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  draw_control(canvas, bar, Relief::sunken, light_gray);
  bar.x1 = std::min(progress_position, bar.x1);
  fill(canvas, bar, bar_color);
}

// --- Tabs ---

void NextstepControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags /*borders*/,
                                         BorderStyle /*border_style*/,
                                         Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // the edge of the page lies in the bar's last rows
  fill(context.canvas, rect, context.palette.get(ColorRole::panel_background));
  draw_page_edge(context.canvas, strip_of(rect, page_side(side), line_width),
                 side);
}

void NextstepControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (!has_area(rect)) {
    return;
  }
  // open to its page between its sides
  const bool vertical = side == Border::left || side == Border::right;
  gfx::Rect gap = strip_of(rect, page_side(side), line_width);
  (vertical ? gap.y0 : gap.x0) += line_width;
  (vertical ? gap.y1 : gap.x1) -= 2 * line_width;
  fill(context.canvas, gap, context.palette.get(ColorRole::panel_background));
  draw_tab(context.canvas, rect, side);
}

void NextstepControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context.canvas, inset_sides(rect, line_width, page_side(side)),
           side);
}

void NextstepControlLook::draw_tab_content_frame(DrawContext& context,
                                                 gfx::Rect& rect,
                                                 const gfx::Color& /*base*/,
                                                 BorderFlags borders) const {
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    draw_control(context.canvas, below, Relief::raised,
                 context.palette.get(ColorRole::panel_background), borders);
  }
  rect = inset_sides(rect, control_inset, borders);
}

std::optional<gfx::Color> NextstepControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void NextstepControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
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

void NextstepControlLook::draw_raised_border(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags borders) const {
  draw_edge(context.canvas, rect, panel_shades(context.palette), Relief::raised,
            borders);
}

void NextstepControlLook::draw_group_frame(DrawContext& context,
                                           gfx::Rect& rect,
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

void NextstepControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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
  const auto [surface, light, line] = panel_shades(context.palette);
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

void NextstepControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // the focus blackens the outer line, as that of a text field
  draw_control_edge(context.canvas, rect, Relief::sunken, black,
                    shows_focus(flags) ? black : dark_gray, borders);
}

// --- Scroll bars ---

float NextstepControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool NextstepControlLook::has_scroll_bar_arrows() const { return true; }

void NextstepControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (has_area(rect)) {
    fill(context.canvas, rect, light_gray);
    fill(context.canvas, rect.inset_by_copy(line_width, line_width),
         groove_gray);
  }
}

void NextstepControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void NextstepControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void NextstepControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  // with nothing to scroll NeXTSTEP leaves the buttons out
  gfx::Rect box = rect.inset_by_copy(line_width, line_width);
  if (!has_area(rect) || !has_area(box) || flags.has(ControlState::disabled)) {
    return;
  }
  draw_control(context.canvas, box, down ? Relief::sunken : Relief::raised,
               down ? white : light_gray);
  draw_arrow(context.canvas, box, direction, black, scroll_arrow);
}

void NextstepControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // as wide as the groove
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const gfx::Rect knob = rect.inset_by_copy(horizontal ? 0 : line_width,
                                            horizontal ? line_width : 0);
  if (!has_area(knob)) {
    return;
  }
  gfx::Rect inside = knob;
  gfx::Canvas& canvas = context.canvas;
  draw_control(canvas, inside, Relief::raised, light_gray);
  // a hollow in its middle, lit from the upper left
  const gfx::Rect hollow = box_in(knob, {dimple, dimple});
  if (inside.width() < 2 * dimple || inside.height() < 2 * dimple) {
    return;
  }
  canvas.fill_ellipse(hollow, {.gradient = gfx::LinearGradient{
                                   .p0 = {hollow.x0, hollow.y0},
                                   .p1 = {hollow.x1, hollow.y1},
                                   .stops = {{{.offset = 0, .color = black},
                                              {.offset = 1, .color = white}}},
                                   .count = 2}});
}

}  // namespace nextsteplook::details
