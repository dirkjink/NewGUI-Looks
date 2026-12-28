// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnumixlook/private/numix_colors.hpp>
#include <libnumixlook/private/numix_control_look.hpp>
#include <libnumixlook/private/numix_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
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

// The look Numix's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/numix-look.md.

namespace numixlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr Shade page_fill{.light = hex(0xFFFFFF), .dark = hex(0x333333)};
constexpr Shade tab_strip{.light = hex(0xE6E6E6), .dark = hex(0x2E2E2E)};
constexpr Shade tab_hover{.light = hex(0xEDEDED), .dark = hex(0x2F2F2F)};
constexpr float selected_line = 2;

// --- Progress bars ---
constexpr float progress_height = 8;
constexpr Shade progress_trough{.light = hex(0xF4F4F4), .dark = hex(0x4B4B4B)};
constexpr Shade progress_line{.light = hex(0xD3D3D3), .dark = hex(0x404040)};

// --- Separators ---
constexpr Shade separator{.light = hex(0xC8C8C8), .dark = hex(0x3D3D3D)};

// --- Scroll bars ---
constexpr float bar_width = 10;
// the bar's first column is a line towards the content
constexpr Shade trough_fill{.light = hex(0xD1D1D1), .dark = hex(0x3A3A3A)};
constexpr float thumb_thickness = 7;
constexpr float thumb_end_inset = 1;
constexpr Shade thumb_hover{.light = hex(0x434343), .dark = hex(0x141414)};
// the accent's tone while the mouse holds it
constexpr float thumb_pressed = 0.92F;
constexpr float dark_thumb_pressed = 1.165F;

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

// The strip of \a rect along \a side, \a thickness wide.
gfx::Rect edge_of(const gfx::Rect& rect, float thickness, Border side) {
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

// The surface of a tab between the lines at both sides of the bar, with a line
// at the end of the tab.
void draw_tab(DrawContext& context, const gfx::Rect& rect,
              const gfx::Color& fill, Border side) {
  const bool across = side == Border::top || side == Border::bottom;
  gfx::Rect tab = inset_sides(rect, line_width,
                              BorderFlags(side) | BorderFlags(page_side(side)));
  if (!has_area(tab)) {
    return;
  }
  draw_lines(
      context.canvas, tab, page_line.for_palette(context.palette),
      across ? Border::left | Border::right : Border::top | Border::bottom);
  if (has_area(tab)) {
    context.canvas.fill_rect(tab, {.color = fill});
  }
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

void NumixControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       const gfx::Color& bar_color,
                                       float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  draw_box(context.canvas,
           {.rect = bar, .radii = gfx::Radii::uniform(corner_radius)},
           progress_trough.for_palette(context.palette),
           progress_line.for_palette(context.palette));
  // inside the border
  gfx::Rect done = bar.inset_by_copy(line_width, line_width);
  done.x1 = std::min(progress_position, done.x1);
  if (has_area(done)) {
    context.canvas.fill_rect(done, {.color = bar_color});
  }
}

// --- Tabs ---

void NumixControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/,
                                      BorderStyle /*border_style*/,
                                      Border /*side*/) const {
  if (!has_area(rect)) {
    return;
  }
  // the border of the page goes around the tabs, with a line between
  context.canvas.fill_rect(rect,
                           {.color = tab_strip.for_palette(context.palette)});
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, page_line.for_palette(context.palette),
             ngui::look::all_borders);
}

void NumixControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (has_area(rect)) {
    // with the accent towards the page
    draw_tab(context, rect, selected_tab.for_palette(context.palette), side);
    context.canvas.fill_rect(edge_of(rect, selected_line, page_side(side)),
                             {.color = accent_of(context.palette)});
  }
}

void NumixControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // only its label, and a little paler under the mouse
  if (flags.has(ControlState::hover) && has_area(rect)) {
    const gfx::Rect inside = inset_sides(
        rect, line_width, BorderFlags(side) | BorderFlags(page_side(side)));
    if (has_area(inside)) {
      context.canvas.fill_rect(
          inside, {.color = tab_hover.for_palette(context.palette)});
    }
  }
}

void NumixControlLook::draw_tab_content_frame(DrawContext& context,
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
             page_fill.for_palette(context.palette),
             page_line.for_palette(context.palette), borders);
    context.canvas.restore();
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> NumixControlLook::tab_background(
    const Palette& palette) const {
  return page_fill.for_palette(palette);
}

// --- Frames and separators ---

void NumixControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   BorderStyle border_style,
                                   ControlStateFlags /*flags*/,
                                   BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, frame_line.for_palette(context.palette),
             borders);
}

void NumixControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags /*flags*/,
                                          BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, frame_line.for_palette(context.palette),
             borders);
}

void NumixControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        BorderFlags borders) const {
  // square and without a surface; widgets::GroupBox as a separator draws one
  // side
  draw_lines(context.canvas, rect, frame_line.for_palette(context.palette),
             borders);
}

void NumixControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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
  const gfx::Paint line{.color = separator.for_palette(context.palette)};
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    canvas.fill_rect({x, rect.y0, x + line_width, rect.y1}, line);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    canvas.fill_rect({rect.x0, y, rect.x1, y + line_width}, line);
  }
}

void NumixControlLook::draw_scroll_view_frame(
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
                     : frame_line.for_palette(context.palette),
             borders);
}

// --- Scroll bars ---

float NumixControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool NumixControlLook::has_scroll_bar_arrows() const { return false; }

void NumixControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; with nothing to scroll the theme has none
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  if (flags.has(ControlState::disabled)) {
    context.canvas.fill_rect(
        rect, {.color = palette.get(ColorRole::panel_background)});
    return;
  }
  context.canvas.fill_rect(rect, {.color = frame_line.for_palette(palette)});
  const gfx::Rect trough = trough_in(rect, orientation);
  if (has_area(trough)) {
    context.canvas.fill_rect(trough,
                             {.color = trough_fill.for_palette(palette)});
  }
}

void NumixControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void NumixControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the trough, whose ends only it knows
}

void NumixControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void NumixControlLook::draw_scroll_bar_thumb(DrawContext& context,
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
    color = toned(accent_of(palette),
                  palette.is_dark() ? dark_thumb_pressed : thumb_pressed);
  } else if (flags.has(ControlState::hover)) {
    color = thumb_hover.for_palette(palette);
  }
  context.canvas.fill_rect(thumb, {.color = color});
}

}  // namespace numixlook::details
