// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmaterialook/private/materia_colors.hpp>
#include <libmaterialook/private/materia_control_look.hpp>
#include <libmaterialook/private/materia_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Materia's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/materia-look.md.

namespace materialook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr float tab_hover_opacity = 0.04F;
constexpr float selected_line = 2;

// --- Progress bars ---
constexpr float progress_height = 4;

// --- Scroll bars ---
constexpr float bar_width = 17;
// the bar's first column is a line towards the content
constexpr float thumb_thickness = 8;
constexpr float thumb_end_inset = 4;
constexpr float thumb_hover_opacity = 0.48F;

// The surface of pages and of the bar with their tabs.
gfx::Color page_fill(const Palette& palette) {
  return palette.get(ColorRole::document_background);
}

// The theme's lines on a page.
gfx::Color page_line(const Palette& palette) {
  return over(ink(palette, divider_opacity), page_fill(palette));
}

// Its lines on the window.
gfx::Color window_line(const Palette& palette) {
  return gray(palette, divider_opacity);
}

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

// \a thickness of \a rect at \a side.
gfx::Rect edge_of(const gfx::Rect& rect, float thickness, Border side) {
  switch (side) {
    case Border::top:
      return {rect.x0, rect.y0, rect.x1,
              std::min(rect.y1, rect.y0 + thickness)};
    case Border::left:
      return {rect.x0, rect.y0, std::min(rect.x1, rect.x0 + thickness),
              rect.y1};
    case Border::right:
      return {std::max(rect.x0, rect.x1 - thickness), rect.y0, rect.x1,
              rect.y1};
    case Border::bottom:
      break;
  }
  return {rect.x0, std::max(rect.y0, rect.y1 - thickness), rect.x1, rect.y1};
}

// A scroll bar without its first column.
gfx::Rect trough_in(const gfx::Rect& rect, layout::Orientation orientation) {
  return inset_sides(rect, line_width,
                     orientation == layout::Orientation::horizontal
                         ? Border::top
                         : Border::left);
}

}  // namespace

// --- Progress bars ---

void MateriaControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         const gfx::Color& bar_color,
                                         float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  context.canvas.fill_rect(bar, {.color = window_line(context.palette)});
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (has_area(done)) {
    context.canvas.fill_rect(done, {.color = bar_color});
  }
}

// --- Tabs ---

void MateriaControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags /*borders*/,
                                        BorderStyle /*border_style*/,
                                        Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // the page's surface and border go around the tabs, with a line between
  const Palette& palette = context.palette;
  context.canvas.fill_rect(rect, {.color = page_fill(palette)});
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, window_line(palette),
             ngui::look::all_borders & ~BorderFlags(page_side(side)));
  draw_lines(context.canvas, inside, page_line(palette), page_side(side));
}

void MateriaControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (has_area(rect)) {
    // the line towards the page, in the accent
    context.canvas.fill_rect(edge_of(rect, selected_line, page_side(side)),
                             {.color = accent_of(context.palette)});
  }
}

void MateriaControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // only its label, with a veil inside the bar's lines under the mouse
  const gfx::Rect inside = inset_sides(
      rect, line_width, BorderFlags(side) | BorderFlags(page_side(side)));
  if (flags.has(ControlState::hover) && has_area(inside)) {
    context.canvas.fill_rect(
        inside, {.color = ink(context.palette, tab_hover_opacity)});
  }
}

void MateriaControlLook::draw_tab_content_frame(DrawContext& context,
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
    context.canvas.fill_rect(rect, {.color = page_fill(context.palette)});
    gfx::Rect inside = rect;
    draw_lines(context.canvas, inside, window_line(context.palette), borders);
    context.canvas.restore();
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> MateriaControlLook::tab_background(
    const Palette& palette) const {
  return page_fill(palette);
}

// --- Frames and separators ---

void MateriaControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     BorderStyle border_style,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, window_line(context.palette), borders);
}

void MateriaControlLook::draw_raised_border(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, window_line(context.palette), borders);
}

void MateriaControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          BorderFlags borders) const {
  // square and without a surface; widgets::GroupBox as a separator draws one
  // side
  draw_lines(context.canvas, rect, window_line(context.palette), borders);
}

void MateriaControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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
  const gfx::Paint line{.color = window_line(context.palette)};
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    canvas.fill_rect({x, rect.y0, x + line_width, rect.y1}, line);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    canvas.fill_rect({rect.x0, y, rect.x1, y + line_width}, line);
  }
}

void MateriaControlLook::draw_scroll_view_frame(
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
  draw_lines(context.canvas, rect,
             focused ? context.palette.get(ColorRole::keyboard_navigation)
                     : window_line(context.palette),
             borders);
}

// --- Scroll bars ---

float MateriaControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool MateriaControlLook::has_scroll_bar_arrows() const { return false; }

void MateriaControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; with nothing to scroll the theme has none, only the list
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  if (flags.has(ControlState::disabled)) {
    context.canvas.fill_rect(rect, {.color = page_fill(palette)});
    return;
  }
  context.canvas.fill_rect(rect, {.color = page_line(palette)});
  const gfx::Rect trough = trough_in(rect, orientation);
  if (has_area(trough)) {
    context.canvas.fill_rect(trough, {.color = page_fill(palette)});
  }
}

void MateriaControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void MateriaControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the trough, whose ends only it knows
}

void MateriaControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void MateriaControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               layout::Orientation orientation,
                                               KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const gfx::Rect room = trough_in(rect, orientation)
                             .inset_by_copy(horizontal ? thumb_end_inset : 0,
                                            horizontal ? 0 : thumb_end_inset);
  const gfx::Rect thumb = band_of(room, thumb_thickness, orientation);
  if (!has_area(room) || !has_area(thumb)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Color color = palette.get(ColorRole::scroll_bar_thumb);
  if (flags.has(ControlState::clicked)) {
    color = over(ink(palette, hint_opacity), page_fill(palette));
  } else if (flags.has(ControlState::hover)) {
    color = over(ink(palette, thumb_hover_opacity), page_fill(palette));
  }
  context.canvas.fill_rrect(capsule_of(thumb), {.color = color});
}

}  // namespace materialook::details
