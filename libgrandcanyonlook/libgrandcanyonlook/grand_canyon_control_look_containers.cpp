// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgrandcanyonlook/private/grand_canyon_colors.hpp>
#include <libgrandcanyonlook/private/grand_canyon_control_look.hpp>
#include <libgrandcanyonlook/private/grand_canyon_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <utility>

// The look Grand Canyon's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/grand-canyon-look.md.

namespace grandcanyonlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Groups: the line, and room for the content ---
constexpr float group_inset = control_inset;

// --- Tabs: how much lower those are whose page is not shown ---
constexpr float tab_step = 2;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 20;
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

// The surface of a tab gets lost in the color of its page.
void draw_mist(gfx::Canvas& canvas, const gfx::Rect& tab, const Theme& theme,
               Border side) {
  constexpr float start = 0.45F;
  constexpr float end = 0.9F;
  gfx::Point from{tab.x0, tab.y0};
  gfx::Point to{tab.x0, tab.y1};
  if (side == Border::bottom) {
    std::swap(from, to);
  } else if (side == Border::left) {
    to = {tab.x1, tab.y0};
  } else if (side == Border::right) {
    from = {tab.x1, tab.y0};
    to = {tab.x0, tab.y0};
  }
  fill(canvas,
       inset_sides(tab, line_width,
                   ngui::look::all_borders & ~BorderFlags(page_side(side))),
       gfx::Paint{
           .gradient = gfx::LinearGradient{
               .p0 = from,
               .p1 = to,
               .stops = {{{.offset = start, .color = theme.paper.with_alpha(0)},
                          {.offset = end, .color = theme.paper}}},
               .count = 2}});
}

// A tab: it lies over the last pixel of the one before it, so that the two
// share a line, and is open to its page.
void draw_tab(DrawContext& context, const gfx::Rect& rect, bool chosen,
              ControlStateFlags flags, Border side) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Rect tab = chosen ? rect : inset_sides(rect, tab_step, side);
  const BorderFlags borders =
      ngui::look::all_borders & ~BorderFlags(page_side(side));
  // the line of the page
  fill(canvas, tab, theme.paper);
  const bool rose = chosen || (flags.has(ControlState::hover) &&
                               !flags.has(ControlState::disabled));
  draw_shell(canvas, tab, rose ? rose_shell(theme) : sand_shell(theme),
             borders);
  draw_mist(canvas, tab, theme, side);
  if (shows_focus(flags)) {
    draw_dotted(canvas, tab.inset_by_copy(focus_inset, focus_inset), theme.ink);
  }
}

// The handle of a scroll bar.
void draw_handle(DrawContext& context, const gfx::Rect& rect, bool rose) {
  const Theme theme = theme_of(context.palette);
  draw_shell(context.canvas, rect,
             rose ? rose_shell(theme) : sand_shell(theme));
}

}  // namespace

// --- Progress bars ---

void GrandCanyonControlLook::draw_status_bar(DrawContext& context,
                                             gfx::Rect& rect,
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
  // a handle in a lane, as long as what is done; of sand, as in the original,
  // unless the program gives a color of its own
  draw_lane(canvas, bar, theme, layout::Orientation::horizontal);
  constexpr float inset = 2;
  const gfx::Rect room = bar.inset_by_copy(inset, inset);
  const float end = std::min(progress_position, room.x1);
  if (end > room.x0) {
    // whole at the beginning, however short it is
    const float shown =
        std::min(room.x1, std::max(end, room.x0 + room.height()));
    canvas.save();
    canvas.clip_rect({room.x0, room.y0, end, room.y1});
    Theme colored = theme;
    colored.accent = bar_color;
    draw_shell(
        canvas, {room.x0, room.y0, shown, room.y1},
        bar_color == theme.accent ? sand_shell(theme) : rose_shell(colored));
    canvas.restore();
  }
}

// --- Tabs ---

void GrandCanyonControlLook::draw_tab_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/,
    BorderStyle /*border_style*/, Border side) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.paper);
  // the first line of the page lies in the bar
  gfx::Rect edge = rect;
  draw_lines(context.canvas, edge, theme.rim, page_side(side));
}

void GrandCanyonControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, true, flags, side);
}

void GrandCanyonControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, false, flags, side);
}

void GrandCanyonControlLook::draw_tab_content_frame(DrawContext& context,
                                                    gfx::Rect& rect,
                                                    const gfx::Color& /*base*/,
                                                    BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Theme theme = theme_of(context.palette);
  draw_outline(
      context.canvas,
      inset_sides(rect, line_width, ngui::look::all_borders & ~borders), theme,
      theme.paper, borders);
  rect = inset_sides(rect, field_inset, borders);
}

std::optional<gfx::Color> GrandCanyonControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void GrandCanyonControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         BorderStyle border_style,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect, theme_of(context.palette).shade, borders);
  }
}

void GrandCanyonControlLook::draw_raised_border(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags /*flags*/,
                                                BorderFlags borders) const {
  draw_relief(context.canvas, rect, theme_of(context.palette), false, borders);
}

void GrandCanyonControlLook::draw_group_frame(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              BorderFlags borders) const {
  // a groove: a dark line, and a light one beside it
  const Theme theme = theme_of(context.palette);
  gfx::Rect groove{rect.x0 + line_width, rect.y0 + line_width, rect.x1,
                   rect.y1};
  draw_lines(context.canvas, groove, theme.light, borders);
  groove = {rect.x0, rect.y0, rect.x1 - line_width, rect.y1 - line_width};
  draw_lines(context.canvas, groove, theme.shade, borders);
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(
      rect, borders == ngui::look::all_borders ? group_inset : line_width,
      borders);
}

void GrandCanyonControlLook::draw_splitter(DrawContext& context,
                                           gfx::Rect& rect,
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
    fill(canvas, {x + 1, y + 1, x + knob, y + knob}, theme.edge);
    fill(canvas, {x, y, x + 2, y + 2}, theme.light);
  }
}

void GrandCanyonControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  if (shows_focus(flags)) {
    // the inner line of the relief has the color of the focus
    gfx::Rect inside = inset_sides(rect, line_width, borders);
    draw_relief(context.canvas, rect, theme, true, borders);
    draw_lines(context.canvas, inside, theme.accent, borders);
    return;
  }
  draw_relief(context.canvas, rect, theme, true, borders);
}

// --- Scroll bars ---

float GrandCanyonControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool GrandCanyonControlLook::has_scroll_bar_arrows() const { return true; }

void GrandCanyonControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.paper);
  draw_lane(context.canvas, rect, theme, orientation);
  if (!flags.has(ControlState::disabled)) {
    return;
  }
  // with nothing to scroll the handle takes all the room between the buttons
  constexpr float button = scroll_bar_size - line_width;
  draw_handle(context,
              orientation == layout::Orientation::vertical
                  ? rect.inset_by_copy(line_width, button)
                  : rect.inset_by_copy(button, line_width),
              false);
}

void GrandCanyonControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void GrandCanyonControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void GrandCanyonControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  // as measured, the arrows up and to the left are not quite in the middle
  gfx::Rect room = rect;
  if (direction == ArrowDirection::up) {
    room.y0 += 2;
  } else if (direction == ArrowDirection::left) {
    room.x0 += 2;
  }
  const bool rose = !flags.has(ControlState::disabled) &&
                    (down || flags.has(ControlState::hover));
  draw_shell(context.canvas, rect,
             rose ? rose_shell(theme) : sand_shell(theme));
  draw_arrow(context.canvas, room, direction, theme.ink, 1);
}

void GrandCanyonControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/,
    KnobStyle /*knob_style*/) const {
  if (!flags.has(ControlState::disabled) && has_area(rect)) {
    draw_handle(context, rect,
                flags.has_any(ControlState::hover | ControlState::clicked));
  }
}

}  // namespace grandcanyonlook::details
