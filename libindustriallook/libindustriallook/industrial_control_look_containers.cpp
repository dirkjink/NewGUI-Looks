// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libindustriallook/private/industrial_colors.hpp>
#include <libindustriallook/private/industrial_control_look.hpp>
#include <libindustriallook/private/industrial_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Industrial's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/industrial-look.md.

namespace industriallook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line, which lies in the bar
constexpr float page_top = line_width;
// how much lower the tabs are that are not chosen
constexpr float tab_gap = 2;

// --- Groups: the line, and room for the content ---
constexpr float group_inset = 4;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 20;
constexpr float scroll_bar_size = 15;
constexpr float scroll_arrow = 7;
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

// A button or the thumb of a scroll bar: a box with a fine edge below and at
// the right.
void draw_bar_part(DrawContext& context, const gfx::Rect& rect,
                   const gfx::Color& face, float line) {
  draw_box(context.canvas, rect, face, tone(face, line));
  constexpr float edge = 0.03F;
  const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  // the pixels in the corners belong to the line
  const gfx::Color color = tone(face, edge);
  fill(context.canvas,
       gfx::Rect{inside.x1 - line_width, inside.y0 + line_width, inside.x1,
                 inside.y1 - line_width},
       color);
  fill(context.canvas,
       gfx::Rect{inside.x0 + line_width, inside.y1 - line_width,
                 inside.x1 - line_width, inside.y1},
       color);
}

// The strip of \a rect that lies \a from to \a to pixels from its side \a side.
gfx::Rect strip(const gfx::Rect& rect, Border side, float from, float to) {
  switch (side) {
    case Border::top:
      return {rect.x0, rect.y0 + from, rect.x1, rect.y0 + to};
    case Border::bottom:
      return {rect.x0, rect.y1 - to, rect.x1, rect.y1 - from};
    case Border::left:
      return {rect.x0 + from, rect.y0, rect.x0 + to, rect.y1};
    case Border::right:
      return {rect.x1 - to, rect.y0, rect.x1 - from, rect.y1};
  }
  return rect;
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
  if (chosen) {
    // it replaces the page's line
    draw_box(canvas, rect, theme.paper, tone(theme.paper, part::line), open);
  } else {
    const gfx::Rect tab =
        inset_sides(inset_sides(rect, tab_gap, side), page_top, page);
    draw_box(canvas, tab, theme.pressed, tone(theme.pressed, part::line), open);
    // it gets darker towards the page
    constexpr std::array<float, 7> steps{0.041F, 0.037F, 0.032F, 0.028F,
                                         0.018F, 0.009F, 0.005F};
    const gfx::Rect inside = inset_sides(tab, line_width, open);
    float at = 0;
    for (const float each : steps) {
      fill(canvas, strip(inside, page, at, at + line_width),
           tone(theme.pressed, each));
      at += line_width;
    }
    // a light edge at the outer side and before it, below the cut corners
    constexpr float light = 0.4F;
    const Border before = side == Border::top || side == Border::bottom
                              ? Border::left
                              : Border::top;
    const gfx::Color edge = theme.dark ? tone(theme.pressed, light / 15)
                                       : mix(theme.pressed, theme.hover, light);
    fill(canvas,
         inset_sides(
             strip(inside, side, 0, line_width), line_width,
             ngui::look::all_borders & ~BorderFlags(side) & ~BorderFlags(page)),
         edge);
    fill(canvas,
         inset_sides(strip(inside, before, 0, line_width), line_width, side),
         edge);
  }
  if (shows_focus(flags)) {
    draw_dotted(canvas,
                inset_sides(rect, control_inset, ngui::look::all_borders),
                theme.ink);
  }
}

}  // namespace

// --- Progress bars ---

void IndustrialControlLook::draw_status_bar(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            const gfx::Color& bar_color,
                                            float progress_position) const {
  // a groove, and in it a box in the application's color
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_rail(context.canvas, bar, tone(theme.paper, part::rail),
            tone(theme.paper, part::rail_line));
  gfx::Rect done = bar.inset_by_copy(line_width, line_width);
  done.x1 = std::min(progress_position, done.x1);
  draw_box(context.canvas, done, bar_color, tone(bar_color, part::hover_line));
}

// --- Tabs ---

void IndustrialControlLook::draw_tab_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/,
    BorderStyle /*border_style*/, Border side) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.paper);
  // the edge of the page lies in the bar
  gfx::Rect page = rect;
  draw_lines(context.canvas, page, tone(theme.paper, part::line),
             page_side(side));
}

void IndustrialControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void IndustrialControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void IndustrialControlLook::draw_tab_content_frame(DrawContext& context,
                                                   gfx::Rect& rect,
                                                   const gfx::Color& /*base*/,
                                                   BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Theme theme = theme_of(context.palette);
  fill(context.canvas,
       inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
       theme.paper);
  draw_outline(context.canvas, rect, tone(theme.paper, part::line), borders);
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> IndustrialControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void IndustrialControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        BorderStyle border_style,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect,
               tone(theme_of(context.palette).paper, part::line), borders);
  }
}

void IndustrialControlLook::draw_raised_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags borders) const {
  const Theme theme = theme_of(context.palette);
  if (has_area(rect)) {
    draw_outline(context.canvas, rect, tone(theme.paper, part::line), borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

void IndustrialControlLook::draw_group_frame(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             BorderFlags borders) const {
  const Theme theme = theme_of(context.palette);
  if (has_area(rect)) {
    draw_outline(context.canvas, rect, tone(theme.paper, part::line), borders);
  }
  // widgets::GroupBox as a separator draws one side
  rect = inset_sides(
      rect, borders == ngui::look::all_borders ? group_inset : line_width,
      borders);
}

void IndustrialControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& base,
                                          layout::Orientation orientation,
                                          ControlStateFlags /*flags*/,
                                          BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  const gfx::Color paper = theme_of(context.palette).paper;
  draw_grip(context.canvas, rect, tone(paper, part::line),
            tone(paper, part::dot),
            orientation == layout::Orientation::horizontal
                ? layout::Orientation::vertical
                : layout::Orientation::horizontal);
}

void IndustrialControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // The content begins beside the line, so that the focus cannot make it wider:
  // it gets the accent.
  const Theme theme = theme_of(context.palette);
  draw_lines(context.canvas, rect,
             shows_focus(flags) ? theme.chosen : tone(theme.paper, part::line),
             borders);
}

// --- Scroll bars ---

float IndustrialControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool IndustrialControlLook::has_scroll_bar_arrows() const { return true; }

void IndustrialControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  // the groove is as wide as the buttons, whose corners it shows through
  draw_rail(context.canvas, rect, tone(theme.paper, part::lane),
            tone(theme.paper, part::lane_line));
  if (flags.has(ControlState::disabled)) {
    // with nothing to scroll the thumb takes the whole bar
    draw_bar_part(context, rect, theme.paper, part::bar_line);
    draw_grip(context.canvas, rect, tone(theme.paper, part::bar_line),
              tone(theme.paper, part::lane), orientation);
  }
}

void IndustrialControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void IndustrialControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void IndustrialControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // over the lines of the bar, which NewGUI leaves free
  const gfx::Rect button = rect.inset_by_copy(-line_width, -line_width);
  const Theme theme = theme_of(context.palette);
  // they stay as they are while there is nothing to scroll
  const bool off = flags.has(ControlState::disabled);
  const bool pressed = down && !off;
  const bool hot = flags.has(ControlState::hover) && !off;
  gfx::Color face = hot ? theme.hover : theme.paper;
  float line = hot ? part::hover_line : part::bar_line;
  if (pressed) {
    face = theme.pressed;
    line = part::line;
  }
  draw_bar_part(context, button, face, line);
  constexpr float pale = 0.2F;
  const gfx::Color ink = pressed || hot || theme.dark
                             ? theme.ink
                             : mix(theme.ink, theme.paper, pale);
  draw_arrow(context.canvas, button, direction, ink, scroll_arrow);
}

void IndustrialControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // from edge to edge of the bar; NewGUI says that it is on while it is held
  const gfx::Rect thumb = orientation == layout::Orientation::vertical
                              ? rect.inset_by_copy(-line_width, 0)
                              : rect.inset_by_copy(0, -line_width);
  const Theme theme = theme_of(context.palette);
  const bool hot = flags.has_any(ControlState::hover | ControlState::clicked |
                                 ControlState::activated);
  const gfx::Color face = hot ? theme.hover : theme.paper;
  const float line = hot ? part::hover_line : part::bar_line;
  draw_bar_part(context, thumb, face, line);
  draw_grip(context.canvas, thumb, tone(face, line), tone(face, part::lane),
            orientation);
}

}  // namespace industriallook::details
