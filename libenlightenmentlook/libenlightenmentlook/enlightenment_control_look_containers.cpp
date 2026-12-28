// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenmentlook/private/enlightenment_colors.hpp>
#include <libenlightenmentlook/private/enlightenment_control_look.hpp>
#include <libenlightenmentlook/private/enlightenment_drawing.hpp>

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

// The look Enlightenment's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/enlightenment-look.md.

namespace enlightenmentlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr float tab_line = 5;

// --- Progress bars ---
constexpr float progress_height = 16;

// --- Scroll bars ---
constexpr float bar_width = 15;
constexpr float thumb_thickness = 5;

}  // namespace

// --- Progress bars ---

void EnlightenmentControlLook::draw_status_bar(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               const gfx::Color& bar_color,
                                               float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  draw_face(canvas, bar, palette.get(ColorRole::document_background));
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  draw_face(canvas, done, bar_color);
}

// --- Tabs ---

void EnlightenmentControlLook::draw_tab_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/,
    BorderStyle /*border_style*/, Border /*side*/) const {
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(
      rect, {.color = context.palette.get(ColorRole::panel_background)});
}

void EnlightenmentControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // with a line in the accent where its page is
  draw_face(context.canvas, rect, held_field.for_palette(context.palette));
  gfx::Rect line = rect;
  switch (side) {
    case Border::top:
      line.y0 = std::max(rect.y0, rect.y1 - tab_line);
      break;
    case Border::bottom:
      line.y1 = std::min(rect.y1, rect.y0 + tab_line);
      break;
    case Border::left:
      line.x0 = std::max(rect.x0, rect.x1 - tab_line);
      break;
    case Border::right:
      line.x1 = std::min(rect.x1, rect.x0 + tab_line);
      break;
  }
  draw_face(context.canvas, line, accent_of(context.palette));
}

void EnlightenmentControlLook::draw_inactive_tab(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border /*side*/,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // only its title, on the bar draw_tab_frame() drew
}

void EnlightenmentControlLook::draw_tab_content_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    BorderFlags borders) const {
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> EnlightenmentControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void EnlightenmentControlLook::draw_border(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           BorderStyle border_style,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, page_line.for_palette(context.palette),
             borders);
}

void EnlightenmentControlLook::draw_raised_border(DrawContext& context,
                                                  gfx::Rect& rect,
                                                  const gfx::Color& /*base*/,
                                                  ControlStateFlags /*flags*/,
                                                  BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, page_line.for_palette(context.palette),
             borders);
}

void EnlightenmentControlLook::draw_group_frame(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                BorderFlags borders) const {
  if (borders != ngui::look::all_borders) {
    // widgets::GroupBox as a separator draws one side
    draw_lines(context.canvas, rect, page_line.for_palette(context.palette),
               borders);
    return;
  }
  // a surface in the window's color above it, without a border
  const gfx::Rect room = rect;
  rect = rect.inset_by_copy(group_room, group_room);
  draw_raised(context.canvas, {.rect = rect, .radii = {}},
              context.palette.get(ColorRole::panel_background), group_shadow,
              room);
}

void EnlightenmentControlLook::draw_splitter(DrawContext& context,
                                             gfx::Rect& rect,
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
  const gfx::Paint line{.color = page_line.for_palette(context.palette)};
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    canvas.fill_rect({x, rect.y0, x + line_width, rect.y1}, line);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    canvas.fill_rect({rect.x0, y, rect.x1, y + line_width}, line);
  }
}

void EnlightenmentControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // the theme's lists have no border; the line shows only the focus
  const Palette& palette = context.palette;
  const gfx::Color ground = palette.get(ColorRole::list_background);
  draw_lines(context.canvas, rect,
             shows_focus(flags) ? accent_of(palette) : ground, borders);
  // NewGUI leaves a pixel between the frame and what it scrolls
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, ground, borders);
}

// --- Scroll bars ---

float EnlightenmentControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool EnlightenmentControlLook::has_scroll_bar_arrows() const { return false; }

void EnlightenmentControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // no trough: what is scrolled seems to go on below the thumb
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::list_background)});
  }
}

void EnlightenmentControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void EnlightenmentControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void EnlightenmentControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void EnlightenmentControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // at the edge of what is scrolled, as wide as the bar under the mouse
  const bool held = flags.has(ControlState::clicked);
  gfx::Rect thumb = rect;
  if (!held && !flags.has(ControlState::hover)) {
    if (orientation == layout::Orientation::horizontal) {
      thumb.y0 = std::max(rect.y0, rect.y1 - thumb_thickness);
    } else {
      thumb.x0 = std::max(rect.x0, rect.x1 - thumb_thickness);
    }
  }
  draw_face(context.canvas, thumb,
            held ? strong_text.for_palette(context.palette)
                 : context.palette.get(ColorRole::scroll_bar_thumb));
}

}  // namespace enlightenmentlook::details
