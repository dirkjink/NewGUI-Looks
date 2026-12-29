// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmistlook/private/mist_colors.hpp>
#include <libmistlook/private/mist_control_look.hpp>
#include <libmistlook/private/mist_drawing.hpp>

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

// The look Mist's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/mist-look.md.

namespace mistlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line, which lies in the bar
constexpr float page_top = line_width;
// how much lower the tabs are that are not chosen
constexpr float tab_gap = 1;
// from the edges of the chosen tab to the dots of the focus
constexpr float tab_focus = 3;

// --- Groups: the line, and room for the content ---
constexpr float group_inset = control_inset;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 20;
constexpr float scroll_bar_size = 15;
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
    draw_dotted(canvas, inset_sides(rect, tab_focus, ngui::look::all_borders),
                theme.ink);
  }
}

}  // namespace

// --- Progress bars ---

void MistControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      const gfx::Color& bar_color,
                                      float progress_position) const {
  // a line around the window's color, and in it a flat box in the application's
  // color
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  draw_box(context.canvas, bar, surface_of(theme_of(context.palette).paper),
           Relief::flat);
  gfx::Rect done = bar.inset_by_copy(line_width, line_width);
  done.x1 = std::min(progress_position, done.x1);
  draw_box(context.canvas, done, surface_of(bar_color), Relief::flat);
}

// --- Tabs ---

void MistControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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

void MistControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void MistControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void MistControlLook::draw_tab_content_frame(DrawContext& context,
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

std::optional<gfx::Color> MistControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void MistControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  BorderStyle border_style,
                                  ControlStateFlags /*flags*/,
                                  BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect,
               surface_of(theme_of(context.palette).paper).dark, borders);
  }
}

void MistControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags borders) const {
  const Surface surface = surface_of(theme_of(context.palette).paper);
  draw_edge(context.canvas, rect, surface.light, surface.dark, borders);
  rect = inset_sides(rect, field_inset, borders);
}

void MistControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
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

void MistControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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

void MistControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // with the focus the line gets the accent
  const Theme theme = theme_of(context.palette);
  draw_lines(context.canvas, rect,
             shows_focus(flags) ? theme.chosen : surface_of(theme.paper).dark,
             borders);
}

// --- Scroll bars ---

namespace {

// NewGUI gives the buttons and the thumb a place inside the line of the bar;
// here they have that line themselves.
gfx::Rect whole_width(const gfx::Rect& rect, layout::Orientation orientation) {
  return orientation == layout::Orientation::vertical
             ? rect.inset_by_copy(-line_width, 0)
             : rect.inset_by_copy(0, -line_width);
}

}  // namespace

float MistControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool MistControlLook::has_scroll_bar_arrows() const { return true; }

void MistControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  // with nothing to scroll the thumb takes the whole bar
  fill(context.canvas, rect,
       flags.has(ControlState::disabled) ? theme.paper : theme.pressed);
  draw_lines(context.canvas, rect, surface_of(theme.paper).dark);
}

void MistControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void MistControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void MistControlLook::draw_scroll_bar_button(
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
  const gfx::Rect button = rect.inset_by_copy(-line_width, -line_width);
  draw_box(context.canvas, button, surface_of(face), Relief::flat);
  // the arrows that point to the end are a pixel nearer to it
  gfx::Rect sign = button;
  if (direction == ArrowDirection::down) {
    sign = sign.offset_by_copy(0, line_width);
  } else if (direction == ArrowDirection::right) {
    sign = sign.offset_by_copy(line_width, 0);
  }
  draw_arrow(context.canvas, sign, direction, theme.ink, scroll_arrow);
}

void MistControlLook::draw_scroll_bar_thumb(DrawContext& context,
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
    draw_box(context.canvas, whole_width(rect, orientation),
             surface_of(hot ? theme.hover : theme.paper), Relief::flat);
  }
}

}  // namespace mistlook::details
