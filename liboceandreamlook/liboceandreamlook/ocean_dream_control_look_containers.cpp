// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboceandreamlook/private/ocean_dream_colors.hpp>
#include <liboceandreamlook/private/ocean_dream_control_look.hpp>
#include <liboceandreamlook/private/ocean_dream_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Ocean Dream's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/ocean-dream-look.md.

namespace oceandreamlook::details {

using ngui::look::ControlState;

namespace {

// --- Groups: the line, and room for the content ---
constexpr float group_inset = control_inset;

// --- Tabs: how much lower those are whose page is not shown ---
constexpr float tab_step = 3;
constexpr float tab_focus_inset = 4;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 20;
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
// share a line. The chosen one covers the line of the page.
void draw_tab(DrawContext& context, const gfx::Rect& rect, bool chosen,
              ControlStateFlags flags, Border side) {
  if (!has_area(rect)) {
    return;
  }
  const Border page = page_side(side);
  const Face face = tab_face(theme_of(context.palette), chosen);
  const gfx::Rect tab = inset_sides(
      chosen ? rect : inset_sides(rect, tab_step, side), line_width, page);
  draw_box(context.canvas, tab, face,
           ngui::look::all_borders & ~BorderFlags(page));
  if (chosen) {
    // open towards its page
    gfx::Rect gap = rect;
    draw_lines(context.canvas, gap, face.color, page);
  }
  if (shows_focus(flags)) {
    draw_dotted(context.canvas,
                tab.inset_by_copy(tab_focus_inset, tab_focus_inset),
                theme_of(context.palette).ink);
  }
}

// The thumb of a scroll bar; its corners are those of the lane.
void draw_thumb(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
                layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, face.line);
  draw_face(canvas, inside, face);
  draw_grips(canvas, rect, face, orientation == layout::Orientation::vertical);
}

}  // namespace

// --- Progress bars ---

void OceanDreamControlLook::draw_status_bar(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            const gfx::Color& bar_color,
                                            float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  // the color keeps a pixel of the lane around it
  draw_box(context.canvas, bar, lane_face(theme_of(context.palette)));
  constexpr float inset = 2;
  gfx::Rect done = bar.inset_by_copy(inset, inset);
  done.x1 = std::min(progress_position, done.x1);
  fill(context.canvas, done, bar_color);
}

// --- Tabs ---

void OceanDreamControlLook::draw_tab_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/,
    BorderStyle /*border_style*/, Border side) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.paper);
  // the line of the page lies in the bar
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge, tab_face(theme, true).line, page_side(side));
}

void OceanDreamControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, true, flags, side);
}

void OceanDreamControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, false, flags, side);
}

void OceanDreamControlLook::draw_tab_content_frame(DrawContext& context,
                                                   gfx::Rect& rect,
                                                   const gfx::Color& /*base*/,
                                                   BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Face face = tab_face(theme_of(context.palette), true);
  gfx::Rect inside =
      inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
  draw_lines(context.canvas, inside, face.line, borders);
  draw_face(context.canvas, inside, face, borders);
  rect = inset_sides(rect, field_inset, borders);
}

std::optional<gfx::Color> OceanDreamControlLook::tab_background(
    const Palette& palette) const {
  // darker than windows
  return tab_face(theme_of(palette), true).color;
}

// --- Frames and separators ---

void OceanDreamControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        BorderStyle border_style,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_outline(context.canvas, rect, theme_of(context.palette).group,
                 borders);
  }
}

void OceanDreamControlLook::draw_raised_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags borders) const {
  Face face = button_face(theme_of(context.palette), State::rest);
  face.color = theme_of(context.palette).paper;
  draw_face(context.canvas, rect, face, borders);
  rect = inset_sides(rect, line_width, borders);
}

void OceanDreamControlLook::draw_group_frame(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             BorderFlags borders) const {
  const Theme theme = theme_of(context.palette);
  const bool whole = borders == ngui::look::all_borders;
  // widgets::GroupBox as a separator draws one side
  gfx::Rect line = rect;
  draw_outline(context.canvas, line, whole ? theme.group : theme.rule, borders);
  rect = inset_sides(rect, whole ? group_inset : line_width, borders);
}

void OceanDreamControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          layout::Orientation /*orientation*/,
                                          ControlStateFlags /*flags*/,
                                          BorderFlags /*borders*/) const {
  // up to seven knobs of three pixels each in the middle
  constexpr float knob = 3;
  constexpr float step = 5;
  constexpr float most = 7;
  gfx::Canvas& canvas = context.canvas;
  const bool upright = rect.height() > rect.width();
  const Theme theme = theme_of(context.palette);
  fill(canvas, rect, theme.paper);
  const float length = upright ? rect.height() : rect.width();
  const auto count =
      static_cast<int>(std::min(std::floor(length / step), most));
  if (count < 1 || std::min(rect.width(), rect.height()) < knob) {
    return;
  }
  const float run = (static_cast<float>(count - 1) * step) + knob;
  const gfx::Rect knobs =
      box_in(rect, upright ? gfx::Size{knob, run} : gfx::Size{run, knob});
  for (int i = 0; i < count; i++) {
    const float along = static_cast<float>(i) * step;
    const float x = knobs.x0 + (upright ? 0 : along);
    const float y = knobs.y0 + (upright ? along : 0);
    // a light and a dark corner, with nothing between them
    fill(canvas, {x, y, x + 2, y + 1}, theme.light);
    fill(canvas, {x, y + 1, x + 1, y + 2}, theme.light);
    fill(canvas, {x + 2, y + 1, x + knob, y + 2}, theme.line);
    fill(canvas, {x + 1, y + 2, x + knob, y + knob}, theme.line);
  }
}

void OceanDreamControlLook::draw_scroll_view_frame(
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
    face.line = theme.accent;
  }
  // the bars and the corner between them are drawn later
  draw_box(context.canvas, rect, face, borders);
  rect = inset_sides(rect, field_inset, borders);
}

// --- Scroll bars ---

float OceanDreamControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool OceanDreamControlLook::has_scroll_bar_arrows() const { return true; }

void OceanDreamControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  const Theme theme = theme_of(context.palette);
  draw_box(context.canvas, rect, lane_face(theme));
  if (!flags.has(ControlState::disabled)) {
    return;
  }
  // with nothing to scroll the thumb takes all the room between the buttons
  const gfx::Rect room = orientation == layout::Orientation::vertical
                             ? rect.inset_by_copy(0, scroll_bar_size)
                             : rect.inset_by_copy(scroll_bar_size, 0);
  draw_thumb(context.canvas, room, knob_face(theme, State::rest), orientation);
}

void OceanDreamControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void OceanDreamControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void OceanDreamControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // as measured, the arrows down and to the right are not quite in the middle
  constexpr float aside = 2;
  gfx::Rect room = rect;
  if (direction == ArrowDirection::down) {
    room.y0 += aside;
  } else if (direction == ArrowDirection::right) {
    room.x0 += aside;
  }
  // its line is that of the bar; pressing changes nothing, nor does it when
  // there is nothing to scroll
  const Theme theme = theme_of(context.palette);
  const bool hovered = (flags.has(ControlState::hover) || down) &&
                       !flags.has(ControlState::disabled);
  draw_box(context.canvas, rect.inset_by_copy(-line_width, -line_width),
           knob_face(theme, hovered ? State::hover : State::rest));
  draw_arrow(context.canvas, room, direction, theme.ink, 1);
}

void OceanDreamControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // as wide as the bar, whose line it covers
  const bool hovered =
      flags.has(ControlState::hover) || flags.has(ControlState::clicked);
  draw_thumb(context.canvas,
             orientation == layout::Orientation::vertical
                 ? rect.inset_by_copy(-line_width, 0)
                 : rect.inset_by_copy(0, -line_width),
             knob_face(theme_of(context.palette),
                       hovered ? State::hover : State::rest),
             orientation);
}

}  // namespace oceandreamlook::details
