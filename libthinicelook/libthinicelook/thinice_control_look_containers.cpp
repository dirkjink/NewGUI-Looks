// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libthinicelook/private/thinice_colors.hpp>
#include <libthinicelook/private/thinice_control_look.hpp>
#include <libthinicelook/private/thinice_drawing.hpp>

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

// The look ThinIce's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/thinice-look.md.

namespace thinicelook::details {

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
constexpr float bar_height = 20;
constexpr float scroll_bar_size = 13;
constexpr float scroll_arrow = 5;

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
  draw_box(canvas, tab, surface_of(chosen ? theme.paper : theme.pressed),
           Relief::raised, open);
  if (chosen) {
    // between its edges the line of the page is open
    const BorderFlags ends = open & ~BorderFlags(side);
    fill(canvas,
         inset_sides(inset_sides(rect, line_width, ends), line_width, side),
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

void ThinIceControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         const gfx::Color& bar_color,
                                         float progress_position) const {
  // a sunk box, and in it, 3 from its edges, one in the application's color
  constexpr float inset = 3;
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  draw_box(context.canvas, bar, surface_of(theme_of(context.palette).pressed),
           Relief::sunk);
  gfx::Rect done = bar.inset_by_copy(inset, inset);
  done.x1 = std::min(progress_position, done.x1);
  fill(context.canvas, done, bar_color);
}

// --- Tabs ---

void ThinIceControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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

void ThinIceControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void ThinIceControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void ThinIceControlLook::draw_tab_content_frame(DrawContext& context,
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

std::optional<gfx::Color> ThinIceControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void ThinIceControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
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

void ThinIceControlLook::draw_raised_border(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags borders) const {
  const Surface surface = surface_of(theme_of(context.palette).paper);
  draw_edge(context.canvas, rect, surface.light, surface.dark, borders);
  rect = inset_sides(rect, field_inset, borders);
}

void ThinIceControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          BorderFlags borders) const {
  if (has_area(rect)) {
    gfx::Rect line = rect;
    draw_lines(context.canvas, line,
               surface_of(theme_of(context.palette).paper).dark, borders);
  }
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(
      rect, borders == ngui::look::all_borders ? group_inset : line_width,
      borders);
}

void ThinIceControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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

void ThinIceControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // beside the edge lies a line in the color of windows, which gets the accent
  // with the focus
  const Theme theme = theme_of(context.palette);
  const Surface paper = surface_of(theme.paper);
  draw_edge(context.canvas, rect, paper.dark, paper.light, borders);
  rect = inset_sides(rect, line_width, borders);
  draw_lines(context.canvas, rect,
             shows_focus(flags) ? theme.chosen : theme.paper, borders);
}

// --- Scroll bars ---

float ThinIceControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool ThinIceControlLook::has_scroll_bar_arrows() const { return true; }

void ThinIceControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_box(context.canvas, rect, surface_of(theme.pressed), Relief::sunk);
  if (flags.has(ControlState::disabled)) {
    // with nothing to scroll the thumb takes all the room between the buttons
    const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
    constexpr float button = scroll_bar_size - (2 * line_width);
    draw_handle(context.canvas,
                orientation == layout::Orientation::vertical
                    ? inside.inset_by_copy(0, button)
                    : inside.inset_by_copy(button, 0),
                surface_of(theme.paper), orientation);
  }
}

void ThinIceControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void ThinIceControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void ThinIceControlLook::draw_scroll_bar_button(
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
  draw_arrow(context.canvas, rect, direction, theme.ink, scroll_arrow);
}

void ThinIceControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               layout::Orientation orientation,
                                               KnobStyle /*knob_style*/) const {
  if (!flags.has(ControlState::disabled) && has_area(rect)) {
    // held it stays as it is under the mouse
    const Theme theme = theme_of(context.palette);
    const bool hot = flags.has_any(ControlState::hover | ControlState::clicked |
                                   ControlState::activated);
    draw_handle(context.canvas, rect,
                surface_of(hot ? theme.hover : theme.paper), orientation);
  }
}

}  // namespace thinicelook::details
