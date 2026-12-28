// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgemlook/private/gem_colors.hpp>
#include <libgemlook/private/gem_control_look.hpp>
#include <libgemlook/private/gem_drawing.hpp>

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

// The look GEM's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/gem-look.md.

namespace gemlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs: the page's line in the bar, and a gap between the tabs and it ---
constexpr float tab_gap = 3;

// --- Groups: the line, and room that NewGUI's controls do without ---
constexpr float group_inset = 3;

// --- Progress bars ---
constexpr float bar_height = 16;

// --- Scroll bars, with the line at both sides ---
constexpr float scroll_bar_size = 19;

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

// The part of \a rect whose distance from \a side is at most \a thickness.
gfx::Rect strip_of(const gfx::Rect& rect, Border side, float thickness) {
  switch (side) {
    case Border::top:
      return {rect.x0, rect.y0, rect.x1,
              std::min(rect.y0 + thickness, rect.y1)};
    case Border::bottom:
      return {rect.x0, std::max(rect.y1 - thickness, rect.y0), rect.x1,
              rect.y1};
    case Border::left:
      return {rect.x0, rect.y0, std::min(rect.x0 + thickness, rect.x1),
              rect.y1};
    case Border::right:
      return {std::max(rect.x1 - thickness, rect.x0), rect.y0, rect.x1,
              rect.y1};
  }
  return rect;
}

// A tab: one of the buttons of which GEM lets one choose one, which is black.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, ControlStateFlags flags) {
  gfx::Rect tab = inset_sides(rect, line_width + tab_gap, page_side(side));
  if (!has_area(tab)) {
    return;
  }
  const Inks inks = inks_of(context.palette);
  draw_box(context.canvas, tab, inks.ink, chosen ? inks.ink : inks.paper);
  draw_focus(context, tab, flags, chosen ? inks.paper : inks.ink);
}

}  // namespace

// --- Progress bars ---

void GemControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     const gfx::Color& bar_color,
                                     float progress_position) const {
  gfx::Rect bar = band_of(rect, scaled(bar_height, context.text),
                          layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Inks inks = inks_of(context.palette);
  draw_box(context.canvas, bar, inks.ink, inks.paper);
  fill(context.canvas,
       {bar.x0, bar.y0, std::min(bar.x1, progress_position), bar.y1},
       bar_color);
}

// --- Tabs ---

void GemControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags /*borders*/,
                                    BorderStyle /*border_style*/,
                                    Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // The line of the page lies in the bar; its sides go on in the page's frame.
  const Inks inks = inks_of(context.palette);
  fill(context.canvas, rect, inks.paper);
  fill(context.canvas, strip_of(rect, page_side(side), line_width), inks.ink);
}

void GemControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void GemControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void GemControlLook::draw_tab_content_frame(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            BorderFlags borders) const {
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    const Inks inks = inks_of(context.palette);
    gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    draw_box(context.canvas, below, inks.ink, inks.paper, line_width, borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> GemControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void GemControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                 const gfx::Color& /*base*/,
                                 BorderStyle border_style,
                                 ControlStateFlags /*flags*/,
                                 BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, inks_of(context.palette).ink, borders);
}

void GemControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags borders) const {
  draw_lines(context.canvas, rect, inks_of(context.palette).ink, borders);
}

void GemControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      BorderFlags borders) const {
  const gfx::Color ink = inks_of(context.palette).ink;
  // widgets::GroupBox as a separator draws one side
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, ink, borders);
    return;
  }
  gfx::Rect line = rect;
  draw_lines(context.canvas, line, ink);
  rect = rect.inset_by_copy(group_inset, group_inset);
}

void GemControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& base,
                                   layout::Orientation orientation,
                                   ControlStateFlags /*flags*/,
                                   BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // GEM has none: a line in the middle shows what one can move
  fill(context.canvas, rect, base);
  fill(context.canvas,
       band_of(rect, line_width,
               orientation == layout::Orientation::horizontal
                   ? layout::Orientation::vertical
                   : layout::Orientation::horizontal),
       inks_of(context.palette).ink);
}

void GemControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags /*flags*/,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  if (!has_area(rect)) {
    return;
  }
  draw_lines(context.canvas, rect, inks_of(context.palette).ink, borders);
  if (border_style != BorderStyle::plain) {
    rect = inset_sides(rect, line_width, borders);
  }
}

// --- Scroll bars ---

float GemControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool GemControlLook::has_scroll_bar_arrows() const { return true; }

void GemControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar with its line; the buttons and the thumb are drawn over it,
  // up to that line
  if (!has_area(rect)) {
    return;
  }
  const Inks inks = inks_of(context.palette);
  const bool upright = orientation == layout::Orientation::vertical;
  const float side = upright ? rect.width() : rect.height();
  const float length = upright ? rect.height() : rect.width();
  gfx::Rect trough = rect;
  draw_box(context.canvas, trough, inks.ink, inks.paper);
  // with nothing to scroll the thumb is as long as the bar and hides the
  // pattern
  if (length > 2 * side && !flags.has(ControlState::disabled)) {
    draw_pattern(context.canvas, trough, inks.paper, inks.tint);
  }
}

void GemControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void GemControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the pattern
}

void GemControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // up to the outer line of the bar, but not towards its middle
  gfx::Rect button = rect.inset_by_copy(-line_width, -line_width);
  switch (direction) {
    case ArrowDirection::up:
      button.y1 = rect.y1;
      break;
    case ArrowDirection::down:
      button.y0 = rect.y0;
      break;
    case ArrowDirection::left:
      button.x1 = rect.x1;
      break;
    default:
      button.x0 = rect.x0;
      break;
  }
  const Inks inks = inks_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  const bool pressed = down && !disabled;
  draw_box(context.canvas, button, inks.ink, pressed ? inks.ink : inks.paper);
  gfx::Color sign = disabled ? inks.gray : inks.ink;
  if (pressed) {
    sign = inks.paper;
  }
  draw_outline_arrow(context.canvas, button, direction, sign);
}

void GemControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags,
                                           layout::Orientation orientation,
                                           KnobStyle /*knob_style*/) const {
  // with nothing to scroll draw_scroll_bar_border() left the bar white
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // its lines at the sides are those of the bar
  gfx::Rect thumb = orientation == layout::Orientation::vertical
                        ? rect.inset_by_copy(-line_width, 0)
                        : rect.inset_by_copy(0, -line_width);
  draw_box(context.canvas, thumb, inks_of(context.palette).ink,
           context.palette.get(ColorRole::scroll_bar_thumb));
}

}  // namespace gemlook::details
