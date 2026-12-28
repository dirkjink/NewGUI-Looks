// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbluecurvelook/private/bluecurve_colors.hpp>
#include <libbluecurvelook/private/bluecurve_control_look.hpp>
#include <libbluecurvelook/private/bluecurve_drawing.hpp>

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

// The look Bluecurve's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/bluecurve-look.md.

namespace bluecurvelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line and the light one inside it, which lie in the bar
constexpr float page_top = 2;
// how much lower the tabs are that are not chosen
constexpr float tab_gap = 1;

// --- Groups: the etched line, and room for the content ---
constexpr float group_inset = 4;

// --- Progress bars and scroll bars, with their lines ---
constexpr float bar_height = 20;
constexpr float scroll_bar_size = 15;
constexpr float scroll_arrow = 7;
constexpr int thumb_grips = 3;
constexpr int handle_grips = 5;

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

// A tab: a box that is open to its page, on whose line the others stand.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, ControlStateFlags flags) {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const Border page = page_side(side);
  const BorderFlags open = ngui::look::all_borders & ~BorderFlags(page);
  if (chosen) {
    // it replaces the lines of the page
    draw_raised(context.canvas, rect, theme, theme.paper, false, open);
  } else {
    draw_raised(context.canvas,
                inset_sides(inset_sides(rect, tab_gap, side), page_top, page),
                theme, theme.pressed, false, open);
  }
  if (shows_focus(flags)) {
    draw_dotted(context.canvas,
                inset_sides(rect, control_inset, ngui::look::all_borders),
                theme.line);
  }
}

}  // namespace

// --- Progress bars ---

void BluecurveControlLook::draw_status_bar(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           const gfx::Color& bar_color,
                                           float progress_position) const {
  // sunk, with what is done in the application's color
  const gfx::Rect bar =
      band_of(rect, bar_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Rect trough = bar;
  draw_lines(context.canvas, trough, theme.soft);
  fill(context.canvas, trough, theme.trough);
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (has_area(done)) {
    constexpr float rim = 1.052F;
    constexpr float edge = 0.72F;
    constexpr float last = 1.622F;
    draw_colored(context.canvas, done, bar_color, shade(bar_color, rim),
                 shade(bar_color, edge), last);
  }
}

// --- Tabs ---

void BluecurveControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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
  // the edge of the page lies in the bar: its line, and one inside it that is
  // light above and at the left
  gfx::Rect page = rect;
  const Border at = page_side(side);
  const bool lit = side == Border::top || side == Border::left;
  draw_lines(context.canvas, page, lit ? theme.light : theme.edge, at);
  draw_lines(context.canvas, page, theme.line, at);
}

void BluecurveControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void BluecurveControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void BluecurveControlLook::draw_tab_content_frame(DrawContext& context,
                                                  gfx::Rect& rect,
                                                  const gfx::Color& /*base*/,
                                                  BorderFlags borders) const {
  // The side left open belongs to the bar, whose last row of pixels lies in
  // the rectangle: it stays.
  const Theme theme = theme_of(context.palette);
  fill(context.canvas,
       inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
       theme.paper);
  draw_lines(context.canvas, rect, theme.line, borders);
  draw_edges(context.canvas, rect, theme.light, theme.edge, borders);
}

std::optional<gfx::Color> BluecurveControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void BluecurveControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       BorderStyle border_style,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags borders) const {
  if (border_style != BorderStyle::none) {
    draw_lines(context.canvas, rect, theme_of(context.palette).soft, borders);
  }
}

void BluecurveControlLook::draw_raised_border(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags /*flags*/,
                                              BorderFlags borders) const {
  const Theme theme = theme_of(context.palette);
  draw_lines(context.canvas, rect, theme.line, borders);
  draw_edges(context.canvas, rect, theme.light, theme.edge, borders);
}

void BluecurveControlLook::draw_group_frame(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            BorderFlags borders) const {
  // an etched line: a dark one, and a light one inside it
  const Theme theme = theme_of(context.palette);
  gfx::Rect lines = rect;
  draw_lines(context.canvas, lines, theme.trough, borders);
  draw_lines(context.canvas, lines, theme.etched, borders);
  // widgets::GroupBox as a separator draws one side
  rect = borders == ngui::look::all_borders
             ? rect.inset_by_copy(group_inset, group_inset)
             : lines;
}

void BluecurveControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& base,
                                         layout::Orientation orientation,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  draw_grip(context.canvas, rect, theme_of(context.palette),
            orientation == layout::Orientation::horizontal
                ? layout::Orientation::vertical
                : layout::Orientation::horizontal,
            handle_grips);
}

void BluecurveControlLook::draw_scroll_view_frame(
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
             shows_focus(flags) ? theme.chosen : theme.soft, borders);
}

// --- Scroll bars ---

float BluecurveControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool BluecurveControlLook::has_scroll_bar_arrows() const { return true; }

void BluecurveControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  if (flags.has(ControlState::disabled)) {
    // with nothing to scroll the thumb takes the whole bar
    draw_raised(context.canvas, rect, theme, theme.paper);
    draw_grip(context.canvas, rect, theme, orientation, thumb_grips);
    return;
  }
  draw_lines(context.canvas, rect, theme.soft);
  fill(context.canvas, rect, theme.trough);
}

void BluecurveControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void BluecurveControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void BluecurveControlLook::draw_scroll_bar_button(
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
  const bool off = flags.has(ControlState::disabled);
  const bool pressed = down && !off;
  gfx::Color face = flags.has(ControlState::hover) ? theme.hover : theme.paper;
  if (pressed) {
    face = theme.pressed;
  } else if (off) {
    face = theme.off;
  }
  draw_raised(context.canvas, button, theme, face, pressed);
  const gfx::Color sign = pressed ? theme.ink : sign_color_of(theme, flags);
  draw_arrow(context.canvas, button, direction, sign, scroll_arrow);
}

void BluecurveControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // from edge to edge of the bar; neither the mouse nor holding it changes it
  const gfx::Rect thumb = orientation == layout::Orientation::vertical
                              ? rect.inset_by_copy(-line_width, 0)
                              : rect.inset_by_copy(0, -line_width);
  const Theme theme = theme_of(context.palette);
  draw_raised(context.canvas, thumb, theme, theme.paper);
  draw_grip(context.canvas, thumb, theme, orientation, thumb_grips);
}

}  // namespace bluecurvelook::details
