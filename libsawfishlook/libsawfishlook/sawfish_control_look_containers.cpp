// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsawfishlook/private/sawfish_colors.hpp>
#include <libsawfishlook/private/sawfish_control_look.hpp>
#include <libsawfishlook/private/sawfish_drawing.hpp>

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

// The look Sawfish's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/sawfish-look.md.

namespace sawfishlook::details {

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

// A tab: a button that lies over the last pixel of the one before it, so that
// the two share a line.
void draw_tab(DrawContext& context, const gfx::Rect& rect, bool chosen,
              ControlStateFlags flags) {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const Accent accent = accent_of(palette);
  const Theme theme = theme_of(palette);
  draw_box(context.canvas, rect,
           chosen ? accent_face(accent.color) : silver_face(theme), theme.line);
  if (shows_focus(flags)) {
    gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
    draw_lines(context.canvas, inside,
               chosen ? accent.text : mark_color_of(palette));
  }
}

}  // namespace

// --- Progress bars ---

void SawfishControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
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
    draw_face(canvas, done, accent_face(bar_color));
    if (end < inside.x1) {
      fill(canvas, {end, inside.y0, end + line_width, inside.y1}, theme.line);
    }
  }
}

// --- Tabs ---

void SawfishControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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

void SawfishControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border /*side*/,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, true, flags);
}

void SawfishControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border /*side*/,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, false, flags);
}

void SawfishControlLook::draw_tab_content_frame(DrawContext& context,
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

std::optional<gfx::Color> SawfishControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void SawfishControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     BorderStyle border_style,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect, theme_of(context.palette).rule, borders);
  }
}

void SawfishControlLook::draw_raised_border(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags borders) const {
  draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
}

void SawfishControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          BorderFlags borders) const {
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge, theme_of(context.palette).rule, borders);
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(
      rect, borders == ngui::look::all_borders ? group_inset : line_width,
      borders);
}

void SawfishControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       layout::Orientation /*orientation*/,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/) const {
  // the edge of a window: silver between two lines, lit from the left or above
  if (!has_area(rect)) {
    return;
  }
  const bool upright = rect.height() > rect.width();
  constexpr BorderFlags sides = BorderFlags(Border::left) | Border::right;
  constexpr BorderFlags ends = BorderFlags(Border::top) | Border::bottom;
  const Theme theme = theme_of(context.palette);
  Face face = silver_face(theme);
  face.raised = false;
  face.level = upright;
  draw_box(context.canvas, rect, face, theme.line, upright ? sides : ends);
}

void SawfishControlLook::draw_scroll_view_frame(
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

float SawfishControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool SawfishControlLook::has_scroll_bar_arrows() const { return true; }

void SawfishControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    Face lane = across(gray_face(theme), orientation);
    lane.raised = false;
    draw_box(context.canvas, rect, lane, theme.line);
  }
}

void SawfishControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void SawfishControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void SawfishControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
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
  const Face face = across(silver_face(theme), orientation);
  draw_box(context.canvas, rect, down ? held(face) : face, theme.line, side);
  draw_arrow(context.canvas, inset_sides(rect, line_width, side), direction,
             theme.ink, 1);
}

void SawfishControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               layout::Orientation orientation,
                                               KnobStyle /*knob_style*/) const {
  if (!flags.has(ControlState::disabled) && has_area(rect)) {
    // it is the same under the mouse and held; the lines beside it are those
    // of the bar
    constexpr BorderFlags upright = BorderFlags(Border::top) | Border::bottom;
    constexpr BorderFlags level = BorderFlags(Border::left) | Border::right;
    const Theme theme = theme_of(context.palette);
    draw_box(context.canvas, rect, across(silver_face(theme), orientation),
             theme.line,
             orientation == layout::Orientation::vertical ? upright : level);
  }
}

}  // namespace sawfishlook::details
