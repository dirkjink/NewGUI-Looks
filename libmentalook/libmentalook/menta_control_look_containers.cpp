// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmentalook/private/menta_colors.hpp>
#include <libmentalook/private/menta_control_look.hpp>
#include <libmentalook/private/menta_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Menta's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/menta-look.md.

namespace mentalook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr gfx::Color page_fill = hex(0xEAEAEA);
// the bar behind the tabs, from its outer edge to the page, and its last row
constexpr Face bar_face{
    .first = hex(0xBABABA), .from = hex(0xCCCCCC), .to = hex(0xD4D4D4)};
constexpr gfx::Color bar_line = hex(0xC4C4C4);
constexpr Face tab_face = falling_face(hex(0xFAFAFA), hex(0xEAEAEA));
constexpr Face tab_hover = falling_face(hex(0xCCCCCC), hex(0xDDDDDD));

// --- Progress bars ---
constexpr float progress_height = 18;
constexpr Face progress_trough = falling_face(hex(0xBDBDBD), hex(0xCBCBCB));
constexpr Tint progress_from{
    .own = hex(0xA9CA86), .tone = {.lightness = 0.98F, .saturation = 0.974F}};
constexpr Tint progress_to{.own = hex(0xBED9A2),
                           .tone = {.lightness = 1.105F, .saturation = 1.046F}};
constexpr Tint progress_light{
    .own = hex(0xB8D39C), .tone = {.lightness = 1.07F, .saturation = 0.959F}};
constexpr Tint progress_line{
    .own = hex(0x8AAF63), .tone = {.lightness = 0.799F, .saturation = 0.803F}};

// --- Scroll bars ---
constexpr float bar_width = 14;
// the colors of the trough and the thumb go across the bar
constexpr Face trough = falling_face(hex(0xD0D0D0), hex(0xE0E0E0));
constexpr Face thumb = falling_face(hex(0xCACACA), hex(0xAAAAAA));
constexpr gfx::Color thumb_line = hex(0x8A8A8A);
constexpr Face arrow_button = falling_face(hex(0xBEBEBE), hex(0xD5D5D5));
constexpr Face arrow_pressed = falling_face(hex(0xABABAB), hex(0xBEBEBE));
constexpr gfx::Color arrow_line = hex(0xC8C8C8);
constexpr float scroll_arrow_half = 3.5F;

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

// A paint that goes from the outer edge of a tab bar in \a rect to the page.
gfx::Paint to_page_paint(const gfx::Rect& rect, Border side,
                         const gfx::Color& from, const gfx::Color& to) {
  const bool upright = side == Border::left || side == Border::right;
  const bool reversed = side == Border::bottom || side == Border::right;
  const gfx::Point start{rect.x0, rect.y0};
  const gfx::Point end =
      upright ? gfx::Point{rect.x1, rect.y0} : gfx::Point{rect.x0, rect.y1};
  return {
      .gradient = gfx::LinearGradient{
          .p0 = reversed ? end : start,
          .p1 = reversed ? start : end,
          .stops = {{{.offset = 0, .color = from}, {.offset = 1, .color = to}}},
          .count = 2}};
}

// The area of a tab inside the lines of the bar at its outer edge and, for the
// first one, at its start, and the line after it.
void draw_tab(DrawContext& context, gfx::Rect rect, const Face& face,
              Border side, bool first) {
  const bool upright = side == Border::left || side == Border::right;
  rect = inset_sides(rect, line_width, side);
  if (first) {
    rect = inset_sides(rect, line_width, upright ? Border::top : Border::left);
  }
  draw_lines(context.canvas, rect, page_line,
             upright ? Border::bottom : Border::right);
  if (has_area(rect)) {
    context.canvas.fill_rect(rect,
                             to_page_paint(rect, side, face.from, face.to));
    if (face.first != face.from) {
      draw_lines(context.canvas, rect, face.first, side);
    }
  }
}

// A paint that goes from one color to the other across a bar in
// \a orientation: from left to right in a vertical one.
gfx::Paint across_paint(const gfx::Rect& rect, layout::Orientation orientation,
                        const gfx::Color& from, const gfx::Color& to) {
  const bool horizontal = orientation == layout::Orientation::horizontal;
  return {
      .gradient = gfx::LinearGradient{
          .p0 = {rect.x0, rect.y0},
          .p1 = horizontal ? gfx::Point{rect.x0, rect.y1}
                           : gfx::Point{rect.x1, rect.y0},
          .stops = {{{.offset = 0, .color = from}, {.offset = 1, .color = to}}},
          .count = 2}};
}

}  // namespace

// --- Progress bars ---

void MentaControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       const gfx::Color& bar_color,
                                       float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  draw_box(context.canvas, capsule_of(bar), progress_trough,
           plain_line(page_line));
  // the filled part has a border of its own and a light line inside it
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (!has_area(done)) {
    return;
  }
  const Face face =
      falling_face(progress_from.of(bar_color), progress_to.of(bar_color));
  draw_box(context.canvas, capsule_of(done), face,
           plain_line(progress_line.of(bar_color)));
  if (const gfx::Rect inside = done.inset_by_copy(line_width, line_width);
      has_area(inside)) {
    draw_box(context.canvas, capsule_of(inside), face,
             plain_line(progress_light.of(bar_color)));
  }
}

// --- Tabs ---

void MentaControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/,
                                      BorderStyle /*border_style*/,
                                      Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // the border goes around bar and page; the row beside the page is the bar's
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, bar_line, page_side(side));
  draw_lines(canvas, inside, page_line,
             ngui::look::all_borders & ~BorderFlags(page_side(side)));
  if (!has_area(inside)) {
    return;
  }
  canvas.fill_rect(inside,
                   to_page_paint(inside, side, bar_face.from, bar_face.to));
  draw_lines(canvas, inside, bar_face.first, side);
}

void MentaControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t /*selected*/, std::int32_t first,
    std::int32_t /*last*/) const {
  if (has_area(rect)) {
    // up to the page, whose color it ends in
    draw_tab(context, rect, tab_face, side, index == first);
  }
}

void MentaControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t /*selected*/, std::int32_t first,
    std::int32_t /*last*/) const {
  // up to the row beside the page
  const gfx::Rect tab = inset_sides(rect, line_width, page_side(side));
  if (has_area(rect) && has_area(tab)) {
    draw_tab(context, tab,
             flags.has(ControlState::hover) ? tab_hover : bar_face, side,
             index == first);
  }
}

void MentaControlLook::draw_tab_content_frame(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              BorderFlags borders) const {
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    const gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    context.canvas.save();
    context.canvas.clip_rect(below);
    draw_box(context.canvas, {.rect = rect, .radii = gfx::Radii::uniform(0)},
             plain_face(page_fill), plain_line(page_line), borders);
    context.canvas.restore();
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> MentaControlLook::tab_background(
    const Palette& /*palette*/) const {
  return page_fill;
}

// --- Frames and separators ---

void MentaControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   BorderStyle border_style,
                                   ControlStateFlags /*flags*/,
                                   BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, page_line, borders);
}

void MentaControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags /*flags*/,
                                          BorderFlags borders) const {
  // nothing of the kind is raised in the theme: its plain border
  draw_lines(context.canvas, rect, page_line, borders);
}

void MentaControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        BorderFlags borders) const {
  // square and without a surface; widgets::GroupBox as a separator draws one
  // side
  draw_lines(context.canvas, rect, page_line, borders);
}

void MentaControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& base,
                                     layout::Orientation orientation,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rect(rect, {.color = base});
  // a line across the split view's direction
  const gfx::Paint line{.color = page_line};
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    canvas.fill_rect({x, rect.y0, x + line_width, rect.y1}, line);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    canvas.fill_rect({rect.x0, y, rect.x1, y + line_width}, line);
  }
}

void MentaControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const bool focused =
      flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
  draw_lines(
      context.canvas, rect,
      focused ? context.palette.get(ColorRole::keyboard_navigation) : page_line,
      borders);
}

// --- Scroll bars ---

float MentaControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool MentaControlLook::has_scroll_bar_arrows() const { return true; }

void MentaControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(
      rect, flags.has(ControlState::disabled)
                ? gfx::Paint{.color = context.palette.get(
                                 ColorRole::panel_background)}
                : across_paint(rect, orientation, trough.from, trough.to));
}

void MentaControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void MentaControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the trough, whose ends only it knows
}

void MentaControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // a line between it and the trough; a click makes it darker
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const bool to_end =
      direction == ArrowDirection::right || direction == ArrowDirection::down;
  Border inner = to_end ? Border::top : Border::bottom;
  if (horizontal) {
    inner = to_end ? Border::left : Border::right;
  }
  gfx::Canvas& canvas = context.canvas;
  draw_lines(canvas, rect, arrow_line, inner);
  if (!has_area(rect)) {
    return;
  }
  const bool disabled = flags.has(ControlState::disabled);
  const Face& face = down && !disabled ? arrow_pressed : arrow_button;
  canvas.fill_rect(rect, falling_paint(rect, face.from, face.to));
  draw_arrow(
      canvas, rect, direction,
      disabled ? disabled_text : context.palette.get(ColorRole::control_text),
      scaled(2 * scroll_arrow_half, context.text) / 2);
}

void MentaControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             layout::Orientation orientation,
                                             KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // as wide as the bar, with round ends; the mouse changes nothing
  context.canvas.fill_rrect(capsule_of(rect), {.color = thumb_line});
  const gfx::Rect body = rect.inset_by_copy(line_width, line_width);
  if (has_area(body)) {
    context.canvas.fill_rrect(
        capsule_of(body),
        across_paint(body, orientation, thumb.from, thumb.to));
  }
}

}  // namespace mentalook::details
