// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libxfcelook/private/xfce_colors.hpp>
#include <libxfcelook/private/xfce_control_look.hpp>
#include <libxfcelook/private/xfce_drawing.hpp>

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

// The look Xfce's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/xfce-look.md.

namespace xfcelook::details {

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
constexpr float scroll_bar_size = 17;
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

// The edge of a tab or a page: light above and at the left, dark below and at
// the right, without the pixels in the corners.
void draw_page_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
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
    fill(canvas, {left, rect.y1 - line_width, right, rect.y1}, surface.dark);
  }
  if (borders.has(Border::right)) {
    fill(canvas, {rect.x1 - line_width, top, rect.x1, bottom}, surface.dark);
  }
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
  draw_page_edge(canvas, tab, surface_of(face), open);
  if (shows_focus(flags)) {
    draw_dotted(canvas,
                inset_sides(rect, control_inset, ngui::look::all_borders),
                theme.ink);
  }
}

}  // namespace

// --- Progress bars ---

void XfceControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      const gfx::Color& bar_color,
                                      float progress_position) const {
  // a groove, and in it a box in the application's color; neither has a line
  // around its edge
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Surface groove = surface_of(theme_of(context.palette).paper);
  draw_gradient(canvas, bar, bar, groove, Fall::down);
  gfx::Rect edge = bar;
  draw_lines(canvas, edge, groove.light, lower_sides);
  edge = bar;
  draw_lines(canvas, edge, groove.dark, upper_sides);
  gfx::Rect done = bar.inset_by_copy(line_width, line_width);
  done.x1 = std::min(progress_position, done.x1);
  if (!has_area(done)) {
    return;
  }
  const Surface surface = surface_of(bar_color);
  draw_gradient(canvas, done, done, surface, Fall::down);
  edge = done;
  draw_lines(canvas, edge, surface.mid);
  draw_page_edge(canvas, done, surface, ngui::look::all_borders);
}

// --- Tabs ---

void XfceControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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
             upper_sides.has(side) ? surface.light : surface.dark, page);
}

void XfceControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void XfceControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void XfceControlLook::draw_tab_content_frame(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Theme theme = theme_of(context.palette);
  fill(context.canvas,
       inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
       theme.paper);
  draw_page_edge(context.canvas, rect, surface_of(theme.paper), borders);
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> XfceControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void XfceControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  BorderStyle border_style,
                                  ControlStateFlags /*flags*/,
                                  BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect,
               surface_of(theme_of(context.palette).paper).dark, borders);
  }
}

void XfceControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags borders) const {
  const Theme theme = theme_of(context.palette);
  const Surface surface = surface_of(theme.paper);
  draw_edge(context.canvas, rect, surface.light, surface.dark, borders);
  rect = inset_sides(rect, line_width, borders);
}

void XfceControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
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

void XfceControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& base,
                                    layout::Orientation orientation,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  constexpr float grip = 4;
  draw_grip(context.canvas, rect, surface_of(theme_of(context.palette).paper),
            grip,
            orientation == layout::Orientation::horizontal
                ? layout::Orientation::vertical
                : layout::Orientation::horizontal);
}

void XfceControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // the content begins beside the lines, so that the focus cannot make them
  // wider: the outer one gets the accent
  const Theme theme = theme_of(context.palette);
  Surface surface = surface_of(theme.paper);
  if (shows_focus(flags)) {
    surface.dark = theme.chosen;
  }
  draw_field_frame(context.canvas, rect, surface, borders);
  rect = inset_sides(rect, field_inset, borders);
}

// --- Scroll bars ---

namespace {

// The gradients of a scroll bar and its thumb run across it.
Fall fall_of(layout::Orientation orientation) {
  return orientation == layout::Orientation::vertical ? Fall::across
                                                      : Fall::down;
}

void draw_thumb(DrawContext& context, const gfx::Rect& rect,
                layout::Orientation orientation) {
  const Surface surface = surface_of(theme_of(context.palette).paper);
  draw_box(context.canvas, rect, surface, {.fall = fall_of(orientation)});
  constexpr float grip = 7;
  draw_grip(context.canvas, rect, surface, grip, orientation);
}

}  // namespace

float XfceControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool XfceControlLook::has_scroll_bar_arrows() const { return true; }

void XfceControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_box(context.canvas, rect, surface_of(theme.pressed),
           {.relief = Relief::hollow, .fall = fall_of(orientation)});
  if (flags.has(ControlState::disabled)) {
    // with nothing to scroll the thumb takes the whole bar
    draw_thumb(context, rect.inset_by_copy(line_width, line_width),
               orientation);
  }
}

void XfceControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void XfceControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void XfceControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // The buttons stay as they are under the mouse, and while there is nothing to
  // scroll.
  const Theme theme = theme_of(context.palette);
  const bool pressed = down && !flags.has(ControlState::disabled);
  draw_box(context.canvas, rect,
           surface_of(pressed ? theme.pressed : theme.paper),
           {.relief = pressed ? Relief::hollow : Relief::raised});
  draw_arrow(context.canvas, rect, direction, theme.ink, scroll_arrow);
}

void XfceControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            layout::Orientation orientation,
                                            KnobStyle /*knob_style*/) const {
  if (!flags.has(ControlState::disabled) && has_area(rect)) {
    // it does not answer to the mouse
    draw_thumb(context, rect, orientation);
  }
}

}  // namespace xfcelook::details
