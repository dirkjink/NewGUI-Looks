// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwaimealook/private/waimea_colors.hpp>
#include <libwaimealook/private/waimea_control_look.hpp>
#include <libwaimealook/private/waimea_drawing.hpp>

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

// The look Waimea's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/waimea-look.md.

namespace waimealook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Groups: the line, and room for the content ---
constexpr float group_inset = control_inset;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 13;
constexpr float scroll_bar_size = 15;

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

// A tab: it lies over the last pixel of the one before it, so that the two
// share a line.
void draw_tab(DrawContext& context, const gfx::Rect& rect, bool chosen,
              ControlStateFlags flags) {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const Accent accent = accent_of(palette);
  const Theme theme = theme_of(palette);
  draw_box(context.canvas, rect,
           chosen ? accent_face(accent.color) : button_face(theme), theme.line);
  if (shows_focus(flags)) {
    gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
    draw_lines(context.canvas, inside,
               chosen ? accent.text : mark_color_of(palette));
  }
}

}  // namespace

// --- Progress bars ---

void WaimeaControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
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
  // the edge below a window, as far as it is done
  draw_box(canvas, bar, plain_face(theme.slot), theme.line);
  const float end = std::min(progress_position, bar.x1);
  if (end > bar.x0) {
    canvas.save();
    canvas.clip_rect({bar.x0, bar.y0, end, bar.y1});
    draw_box(canvas, bar, edge_face(bar_color), theme.line);
    canvas.restore();
  }
}

// --- Tabs ---

void WaimeaControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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

void WaimeaControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border /*side*/,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, true, flags);
}

void WaimeaControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border /*side*/,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, false, flags);
}

void WaimeaControlLook::draw_tab_content_frame(DrawContext& context,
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

std::optional<gfx::Color> WaimeaControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void WaimeaControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    BorderStyle border_style,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect, theme_of(context.palette).rule, borders);
  }
}

void WaimeaControlLook::draw_raised_border(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags borders) const {
  draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
}

void WaimeaControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         BorderFlags borders) const {
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge, theme_of(context.palette).rule, borders);
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(
      rect, borders == ngui::look::all_borders ? group_inset : line_width,
      borders);
}

void WaimeaControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      layout::Orientation /*orientation*/,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/) const {
  // the edge below a window between its two lines
  if (!has_area(rect)) {
    return;
  }
  const bool upright = rect.height() > rect.width();
  constexpr BorderFlags sides = BorderFlags(Border::left) | Border::right;
  constexpr BorderFlags ends = BorderFlags(Border::top) | Border::bottom;
  draw_box(context.canvas, rect, edge_face(green),
           theme_of(context.palette).line, upright ? sides : ends);
}

void WaimeaControlLook::draw_scroll_view_frame(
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
             shows_focus(flags) ? mark_color_of(context.palette)
                                : theme_of(context.palette).line,
             borders);
}

// --- Scroll bars ---

float WaimeaControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool WaimeaControlLook::has_scroll_bar_arrows() const { return true; }

void WaimeaControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_box(context.canvas, rect, plain_face(theme.slot), theme.line);
  }
}

void WaimeaControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void WaimeaControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void WaimeaControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  // with nothing to scroll there are no buttons
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const Face face = button_face(theme);
  draw_box(context.canvas, rect, down ? turned(face) : face, theme.line);
  draw_arrow(context.canvas, rect, direction, theme.ink, 1);
}

void WaimeaControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/,
    KnobStyle /*knob_style*/) const {
  if (!flags.has(ControlState::disabled) && has_area(rect)) {
    // golden, as all that is dragged; the same under the mouse and held
    draw_box(context.canvas, rect, grip_face(), theme_of(context.palette).line);
  }
}

}  // namespace waimealook::details
