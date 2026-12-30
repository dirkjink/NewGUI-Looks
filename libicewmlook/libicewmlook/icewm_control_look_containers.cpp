// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libicewmlook/private/icewm_colors.hpp>
#include <libicewmlook/private/icewm_control_look.hpp>
#include <libicewmlook/private/icewm_drawing.hpp>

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

// The look IceWM's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/icewm-look.md.

namespace icewmlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line, which lies in the bar
constexpr float page_top = line_width;
// how much lower the tabs are that are not chosen
constexpr float tab_gap = 2;
// from the edges of the chosen tab to the dots of the focus, and from the page
constexpr float tab_focus = 4;
constexpr float tab_focus_at_page = 3;

// --- Groups: the line, and room for the content ---
constexpr float group_inset = control_inset;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 16;
constexpr float scroll_bar_size = 16;
constexpr float scroll_arrow = 7;

constexpr BorderFlags upper_sides = BorderFlags(Border::left) | Border::top;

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

// The handle of a scroll bar.
void draw_thumb(gfx::Canvas& canvas, const gfx::Rect& rect,
                const Surface& surface, layout::Orientation orientation) {
  draw_button_box(canvas, rect, surface);
  draw_grip(canvas, rect, surface, orientation);
}

// A tab: a raised box that is open to its page, on whose line the others stand.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, ControlStateFlags flags) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const Border page = page_side(side);
  const BorderFlags open = ngui::look::all_borders & ~BorderFlags(page);
  const gfx::Rect above = inset_sides(rect, page_top, page);
  const gfx::Rect tab = chosen ? above : inset_sides(above, tab_gap, side);
  draw_button_box(canvas, tab, surface_of(theme.paper), false, open);
  if (chosen) {
    // between its edges, of which the lower ones have two lines, the line of
    // the page is open
    fill(canvas,
         inset_sides(inset_sides(rect, line_width, open), line_width,
                     open & ~upper_sides),
         theme.paper);
  }
  if (shows_focus(flags)) {
    draw_dotted(canvas,
                inset_sides(inset_sides(rect, tab_focus_at_page, page),
                            tab_focus, open),
                theme.ink);
  }
}

}  // namespace

// --- Progress bars ---

void IceWMControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       const gfx::Color& bar_color,
                                       float progress_position) const {
  // a sunk box, filled in the application's color
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  draw_box(context.canvas, bar, surface_of(theme_of(context.palette).paper),
           Relief::sunk);
  gfx::Rect done = bar.inset_by_copy(line_width, line_width);
  done.x1 = std::min(progress_position, done.x1);
  fill(context.canvas, done, bar_color);
}

// --- Tabs ---

void IceWMControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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

void IceWMControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void IceWMControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void IceWMControlLook::draw_tab_content_frame(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Theme theme = theme_of(context.palette);
  fill(context.canvas,
       inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
       theme.paper);
  const Surface surface = surface_of(theme.paper);
  draw_edge(context.canvas, rect, surface.light, surface.dark, borders);
  rect = inset_sides(rect, field_inset, borders);
}

std::optional<gfx::Color> IceWMControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void IceWMControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   BorderStyle border_style,
                                   ControlStateFlags /*flags*/,
                                   BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const Surface paper = surface_of(theme_of(context.palette).paper);
  gfx::Rect beside = inset_sides(rect, line_width, borders);
  draw_lines(context.canvas, rect, paper.dark, borders);
  // a rule between controls, which has one side, is a dark line and a light one
  constexpr BorderFlags left = Border::left;
  constexpr BorderFlags top = Border::top;
  if (border_style == BorderStyle::fancy &&
      (borders == left || borders == top)) {
    draw_lines(context.canvas, beside, paper.light, borders);
  }
}

void IceWMControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags /*flags*/,
                                          BorderFlags borders) const {
  const Surface surface = surface_of(theme_of(context.palette).paper);
  draw_edge(context.canvas, rect, surface.light, surface.dark, borders);
  rect = inset_sides(rect, field_inset, borders);
}

void IceWMControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        BorderFlags borders) const {
  const gfx::Rect frame = rect;
  if (has_area(rect)) {
    draw_rule(context.canvas, rect, surface_of(theme_of(context.palette).paper),
              borders);
  }
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(
      frame, borders == ngui::look::all_borders ? group_inset : 2 * line_width,
      borders);
}

void IceWMControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& base,
                                     layout::Orientation orientation,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  draw_grip(context.canvas, rect, surface_of(theme_of(context.palette).paper),
            orientation == layout::Orientation::horizontal
                ? layout::Orientation::vertical
                : layout::Orientation::horizontal);
}

void IceWMControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // beside the edge lies a line in the color of windows, where the dots of the
  // focus are
  const Theme theme = theme_of(context.palette);
  const Surface paper = surface_of(theme.paper);
  draw_edge(context.canvas, rect, paper.dark, paper.light, borders);
  rect = inset_sides(rect, line_width, borders);
  const gfx::Rect area = rect;
  draw_lines(context.canvas, rect, theme.paper, borders);
  if (shows_focus(flags) && has_area(area)) {
    // a side without an edge has no dots either
    context.canvas.save();
    context.canvas.clip_rect(area);
    draw_dotted(
        context.canvas,
        inset_sides(area, -line_width, ngui::look::all_borders & ~borders),
        theme.ink);
    context.canvas.restore();
  }
}

// --- Scroll bars ---

float IceWMControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool IceWMControlLook::has_scroll_bar_arrows() const { return true; }

void IceWMControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_box(context.canvas, rect, surface_of(theme.paper), Relief::sunk);
  if (flags.has(ControlState::disabled)) {
    // with nothing to scroll the thumb takes all the room between the buttons
    const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
    constexpr float button = scroll_bar_size - (2 * line_width);
    draw_thumb(context.canvas,
               orientation == layout::Orientation::vertical
                   ? inside.inset_by_copy(0, button)
                   : inside.inset_by_copy(button, 0),
               surface_of(theme.chosen), orientation);
  }
}

void IceWMControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void IceWMControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void IceWMControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool enabled = !flags.has(ControlState::disabled);
  const bool pressed = enabled && down;
  Surface surface = surface_of(theme.chosen);
  if (pressed) {
    // it lacks the dark line of other buttons
    surface.dark = surface.face;
  }
  draw_button_box(context.canvas, rect, surface, pressed);
  // as measured: those up and to the left are a pixel nearer to their end
  constexpr float nearer = -line_width;
  const gfx::Rect place =
      rect.offset_by_copy(direction == ArrowDirection::left ? nearer : 0,
                          direction == ArrowDirection::up ? nearer : 0);
  draw_arrow(context.canvas, place, direction, enabled ? theme.ink : theme.gray,
             scroll_arrow);
}

void IceWMControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             layout::Orientation orientation,
                                             KnobStyle /*knob_style*/) const {
  if (!flags.has(ControlState::disabled) && has_area(rect)) {
    // it is the same under the mouse and held
    draw_thumb(context.canvas, rect,
               surface_of(theme_of(context.palette).chosen), orientation);
  }
}

}  // namespace icewmlook::details
