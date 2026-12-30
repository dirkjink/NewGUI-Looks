// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgliderlook/private/glider_colors.hpp>
#include <libgliderlook/private/glider_control_look.hpp>
#include <libgliderlook/private/glider_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Glider's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/glider-look.md.

namespace gliderlook::details {

using ngui::look::ControlState;

namespace {

// --- Groups: the line, and room for the content ---
constexpr float group_inset = control_inset;

// --- Tabs: how much lower those are whose page is not shown ---
constexpr float tab_step = 2;
constexpr float tab_focus_inset = 4;
constexpr float tab_focus_inset_to_page = 2;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 20;
constexpr float scroll_bar_size = 19;
// the buttons and the handle lie inside its lines
constexpr float scroll_button_size = 15;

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

// A tab: it lies over the last pixel of the one before it. The chosen one
// covers the lines of the page.
void draw_tab(DrawContext& context, const gfx::Rect& rect, bool chosen,
              ControlStateFlags flags, Border side) {
  if (!has_area(rect)) {
    return;
  }
  const Border page = page_side(side);
  const Theme theme = theme_of(context.palette);
  const gfx::Rect tab = chosen ? rect
                               : inset_sides(inset_sides(rect, tab_step, side),
                                             2 * line_width, page);
  if (!has_area(tab)) {
    return;
  }
  draw_face(context.canvas, tab, tab_face(theme, chosen),
            ngui::look::all_borders & ~BorderFlags(page));
  if (shows_focus(flags)) {
    gfx::Rect line = inset_sides(rect, tab_focus_inset,
                                 ngui::look::all_borders & ~BorderFlags(page));
    line = inset_sides(line, (2 * line_width) + tab_focus_inset_to_page, page);
    draw_focus(context.canvas, line, theme);
  }
}

// The thumb of a scroll bar.
void draw_thumb(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
                layout::Orientation orientation) {
  const bool upright = orientation == layout::Orientation::vertical;
  draw_face(canvas, rect, face, ngui::look::all_borders, upright);
  draw_grips(canvas, rect, face, upright);
}

}  // namespace

// --- Progress bars ---

void GliderControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        const gfx::Color& bar_color,
                                        float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  draw_face(context.canvas, bar, lane_face(theme_of(context.palette), true));
  gfx::Rect done = bar.inset_by_copy(field_inset, field_inset);
  done.x1 = std::min(progress_position, done.x1);
  // the color rises like a button
  draw_face(context.canvas, done, shaded_face(bar_color));
}

// --- Tabs ---

void GliderControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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
  // the lines of the page lie in the bar
  const Border page = page_side(side);
  gfx::Rect edge = rect;
  switch (page) {
    case Border::bottom:
      edge.y0 = edge.y1 - (2 * line_width);
      break;
    case Border::top:
      edge.y1 = edge.y0 + (2 * line_width);
      break;
    case Border::right:
      edge.x0 = edge.x1 - (2 * line_width);
      break;
    case Border::left:
      edge.x1 = edge.x0 + (2 * line_width);
      break;
  }
  // that side of the page which is towards the tabs
  draw_edges(context.canvas, edge, tab_face(theme, true), side);
}

void GliderControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, true, flags, side);
}

void GliderControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, false, flags, side);
}

void GliderControlLook::draw_tab_content_frame(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  draw_face(context.canvas,
            inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
            tab_face(theme_of(context.palette), true), borders);
  rect = inset_sides(rect, field_inset, borders);
}

std::optional<gfx::Color> GliderControlLook::tab_background(
    const Palette& palette) const {
  // that of windows
  return tab_face(theme_of(palette), true).upper;
}

// --- Frames and separators ---

void GliderControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    BorderStyle border_style,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect,
               lane_face(theme_of(context.palette), true).dark, borders);
  }
}

void GliderControlLook::draw_raised_border(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags borders) const {
  draw_edges(context.canvas, rect, tab_face(theme_of(context.palette), true),
             borders);
}

void GliderControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         BorderFlags borders) const {
  // widgets::GroupBox as a separator draws one side
  const bool whole = borders == ngui::look::all_borders;
  gfx::Rect line = rect;
  draw_groove(context.canvas, line, tab_face(theme_of(context.palette), true),
              borders);
  rect = inset_sides(rect, whole ? group_inset : line_width, borders);
}

void GliderControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      layout::Orientation /*orientation*/,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/) const {
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.paper);
  draw_grips(context.canvas, rect, tab_face(theme, true),
             rect.height() > rect.width());
}

void GliderControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  Face face = field_face(theme, false);
  if (shows_focus(flags)) {
    face.line = face.light = theme.accent;
  }
  // the bars and the corner between them are drawn later
  draw_face(context.canvas, rect, face, borders);
  rect = inset_sides(rect, field_inset, borders);
}

// --- Scroll bars ---

float GliderControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool GliderControlLook::has_scroll_bar_arrows() const { return true; }

void GliderControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  draw_face(context.canvas, rect, lane_face(theme, disabled));
  if (!disabled) {
    return;
  }
  // with nothing to scroll the thumb takes all the room between the buttons
  constexpr float button = field_inset + scroll_button_size;
  const gfx::Rect room = orientation == layout::Orientation::vertical
                             ? rect.inset_by_copy(field_inset, button)
                             : rect.inset_by_copy(button, field_inset);
  draw_thumb(context.canvas, room, knob_face(theme, State::rest), orientation);
}

void GliderControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void GliderControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void GliderControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // inside the lines of the bar, of which NewGUI leaves out only one; as
  // measured, pressing changes nothing
  const gfx::Rect place = rect.inset_by_copy(line_width, line_width);
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  const bool hovered = (flags.has(ControlState::hover) || down) && !disabled;
  draw_face(context.canvas, place,
            knob_face(theme, hovered ? State::hover : State::rest),
            ngui::look::all_borders,
            orientation == layout::Orientation::vertical);
  // the arrow is half a pixel below the middle, or to the right of it
  gfx::Rect room = place;
  if (orientation == layout::Orientation::vertical) {
    room.y0 += line_width;
  } else {
    room.x0 += line_width;
  }
  draw_arrow(context.canvas, room, direction, disabled ? theme.gray : theme.ink,
             1);
}

void GliderControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              layout::Orientation orientation,
                                              KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  const bool hovered =
      flags.has(ControlState::hover) || flags.has(ControlState::clicked);
  draw_thumb(context.canvas,
             orientation == layout::Orientation::vertical
                 ? rect.inset_by_copy(line_width, 0)
                 : rect.inset_by_copy(0, line_width),
             knob_face(theme_of(context.palette),
                       hovered ? State::hover : State::rest),
             orientation);
}

}  // namespace gliderlook::details
