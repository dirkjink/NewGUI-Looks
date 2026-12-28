// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libarclook/private/arc_colors.hpp>
#include <libarclook/private/arc_control_look.hpp>
#include <libarclook/private/arc_drawing.hpp>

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

// The look Arc's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/arc-look.md.

namespace arclook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr Shade page_fill{.light = hex(0xFFFFFF), .dark = hex(0x404552)};
constexpr Shade tab_hover{.light = hex(0xFAFBFB), .dark = hex(0x3C404E)};

// --- Progress bars ---
constexpr float progress_height = 6;
constexpr Shade progress_trough{.light = hex(0xCFD6E6), .dark = hex(0x2D303B)};

// --- Scroll bars ---
constexpr float bar_width = 13;
// the bar's first column is a line towards the content
constexpr Shade trough_fill{.light = hex(0xFCFCFC), .dark = hex(0x3E434F)};
constexpr float thumb_thickness = 6;
constexpr float thumb_end_inset = 3;
constexpr Shade thumb_hover{.light = hex(0xC7C9CD), .dark = hex(0x676B78)};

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

void draw_tab(DrawContext& context, const gfx::Rect& tab,
              const gfx::Color& fill, Border side) {
  const BorderFlags borders =
      ngui::look::all_borders & ~BorderFlags(page_side(side));
  draw_box(context.canvas,
           {.rect = tab, .radii = radii_of(corner_radius, borders)}, fill,
           page_line.for_palette(context.palette), borders);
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

void ArcControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     const gfx::Color& bar_color,
                                     float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  context.canvas.fill_rrect(
      capsule_of(bar), {.color = progress_trough.for_palette(context.palette)});
  // round at both of its ends
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (has_area(done)) {
    context.canvas.fill_rrect(capsule_of(done), {.color = bar_color});
  }
}

// --- Tabs ---

void ArcControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags /*borders*/,
                                    BorderStyle /*border_style*/,
                                    Border side) const {
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(
      rect, {.color = context.palette.get(ColorRole::panel_background)});
  // only the border of the page, which the selected tab leaves open
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, page_line.for_palette(context.palette),
             page_side(side));
}

void ArcControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (has_area(rect)) {
    // in the page's color and open to it
    draw_tab(context, rect, page_fill.for_palette(context.palette), side);
  }
}

void ArcControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // only its label, but under the mouse a tab up to the border of the page
  if (flags.has(ControlState::hover) && has_area(rect)) {
    draw_tab(context, inset_sides(rect, line_width, page_side(side)),
             tab_hover.for_palette(context.palette), side);
  }
}

void ArcControlLook::draw_tab_content_frame(DrawContext& context,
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

std::optional<gfx::Color> ArcControlLook::tab_background(
    const Palette& palette) const {
  return page_fill.for_palette(palette);
}

// --- Frames and separators ---

void ArcControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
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

void ArcControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, page_line.for_palette(context.palette),
             borders);
}

void ArcControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      BorderFlags borders) const {
  // square and without a surface; widgets::GroupBox as a separator draws one
  // side
  draw_lines(context.canvas, rect, page_line.for_palette(context.palette),
             borders);
}

void ArcControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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

void ArcControlLook::draw_scroll_view_frame(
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
                     : page_line.for_palette(context.palette),
             borders);
}

// --- Scroll bars ---

float ArcControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool ArcControlLook::has_scroll_bar_arrows() const { return false; }

void ArcControlLook::draw_scroll_bar_border(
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
  context.canvas.fill_rect(rect, {.color = page_line.for_palette(palette)});
  const gfx::Rect trough = trough_in(rect, orientation);
  if (has_area(trough)) {
    context.canvas.fill_rect(trough,
                             {.color = trough_fill.for_palette(palette)});
  }
}

void ArcControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void ArcControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the trough, whose ends only it knows
}

void ArcControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void ArcControlLook::draw_scroll_bar_thumb(DrawContext& context,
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
    color = accent_of(palette);
  } else if (flags.has(ControlState::hover)) {
    color = thumb_hover.for_palette(palette);
  }
  context.canvas.fill_rrect(capsule_of(thumb), {.color = color});
}

}  // namespace arclook::details
