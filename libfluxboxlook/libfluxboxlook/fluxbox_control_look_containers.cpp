// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfluxboxlook/private/fluxbox_colors.hpp>
#include <libfluxboxlook/private/fluxbox_control_look.hpp>
#include <libfluxboxlook/private/fluxbox_drawing.hpp>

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

// The look Fluxbox's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/fluxbox-look.md.

namespace fluxboxlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Groups: the line, and room for the content ---
constexpr float group_inset = control_inset;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 14;
constexpr float scroll_bar_size = 16;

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

// A tab at \a side of its page: a button without room between it and the next
// one, of which only the \a first has a line at its near end.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool first, bool chosen, ControlStateFlags flags) {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const Theme theme = theme_of(palette);
  const Accent accent = accent_of(palette);
  BorderFlags borders = ngui::look::all_borders;
  if (!first) {
    const bool upright = side == Border::top || side == Border::bottom;
    borders &= ~BorderFlags(upright ? Border::left : Border::top);
  }
  draw_box(context.canvas, rect, theme, chosen ? accent.face : face_of(theme),
           borders);
  if (shows_focus(flags)) {
    gfx::Rect inside = inset_sides(rect, line_width, borders);
    draw_lines(context.canvas, inside,
               chosen ? accent.text : focus_color_of(palette));
  }
}

}  // namespace

// --- Progress bars ---

void FluxboxControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         const gfx::Color& bar_color,
                                         float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  gfx::Rect inside = bar;
  draw_lines(canvas, inside, theme.line);
  fill(canvas, inside, theme.field);
  const float end = std::min(progress_position, inside.x1);
  if (end > inside.x0) {
    const gfx::Rect done{inside.x0, inside.y0, end, inside.y1};
    fill(canvas, done, gradient(done, ends_of(context.palette, bar_color)));
    if (end < inside.x1) {
      fill(canvas, {end, inside.y0, end + line_width, inside.y1}, theme.line);
    }
  }
}

// --- Tabs ---

void FluxboxControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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
  // the line of the page lies in the bar
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge, theme.line, page_side(side));
}

void FluxboxControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t /*selected*/, std::int32_t first,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, index == first, true, flags);
}

void FluxboxControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t /*selected*/, std::int32_t first,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, index == first, false, flags);
}

void FluxboxControlLook::draw_tab_content_frame(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Theme theme = theme_of(context.palette);
  fill(context.canvas,
       inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
       theme.paper);
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge, theme.line, borders);
  rect = inset_sides(rect, field_inset, borders);
}

std::optional<gfx::Color> FluxboxControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void FluxboxControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     BorderStyle border_style,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect, theme_of(context.palette).rule, borders);
  }
}

void FluxboxControlLook::draw_raised_border(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags borders) const {
  draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
}

void FluxboxControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          BorderFlags borders) const {
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge, theme_of(context.palette).rule, borders);
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(
      rect, borders == ngui::look::all_borders ? group_inset : line_width,
      borders);
}

void FluxboxControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       layout::Orientation /*orientation*/,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/) const {
  // the bar below a window: a surface with a line on either side
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  constexpr BorderFlags sides = BorderFlags(Border::left) | Border::right;
  constexpr BorderFlags ends = BorderFlags(Border::top) | Border::bottom;
  draw_box(context.canvas, rect, theme, face_of(theme),
           rect.height() > rect.width() ? sides : ends);
}

void FluxboxControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // with the focus the line itself has the color of that
  draw_lines(context.canvas, rect,
             shows_focus(flags) ? focus_color_of(context.palette)
                                : theme_of(context.palette).line,
             borders);
}

// --- Scroll bars ---

float FluxboxControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool FluxboxControlLook::has_scroll_bar_arrows() const { return true; }

void FluxboxControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_box(context.canvas, rect, theme,
             {.top = theme.slot, .bottom = theme.slot});
  }
}

void FluxboxControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void FluxboxControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void FluxboxControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  // with nothing to scroll there are no buttons
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // its line toward the handle; the others are those of the bar
  const auto side = [direction] {
    switch (direction) {
      case ArrowDirection::left:
        return Border::right;
      case ArrowDirection::right:
        return Border::left;
      case ArrowDirection::up:
        return Border::bottom;
      default:
        return Border::top;
    }
  }();
  const Theme theme = theme_of(context.palette);
  draw_box(context.canvas, rect, theme, face_of(theme), side);
  if (down) {
    draw_pressed(context.canvas, inset_sides(rect, line_width, side));
  }
  draw_arrow(context.canvas, inset_sides(rect, line_width, side), direction,
             down ? pressed_text : theme.ink, 1);
}

void FluxboxControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               layout::Orientation orientation,
                                               KnobStyle /*knob_style*/) const {
  if (!flags.has(ControlState::disabled) && has_area(rect)) {
    // it is the same under the mouse and held; the lines beside it are those
    // of the bar
    const Theme theme = theme_of(context.palette);
    constexpr BorderFlags upright = BorderFlags(Border::top) | Border::bottom;
    constexpr BorderFlags level = BorderFlags(Border::left) | Border::right;
    draw_box(context.canvas, rect, theme, face_of(theme),
             orientation == layout::Orientation::vertical ? upright : level);
  }
}

}  // namespace fluxboxlook::details
