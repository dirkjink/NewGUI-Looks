// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgreybirdlook/private/greybird_colors.hpp>
#include <libgreybirdlook/private/greybird_control_look.hpp>
#include <libgreybirdlook/private/greybird_drawing.hpp>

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

// The look Greybird's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/greybird-look.md.

namespace greybirdlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr float tab_gap = 4;
constexpr Shade page_fill{.light = hex(0xD9D9D9), .dark = hex(0x3E4142)};

// --- Progress bars ---
constexpr float progress_height = 10;
constexpr float progress_radius = 3;
constexpr Shade progress_trough{.light = hex(0xB3B3B3), .dark = hex(0x313334)};
constexpr Tone progress_from = both(1.098F);
constexpr Tone progress_to = both(0.903F);
constexpr Tone progress_line = both(0.7F);

// --- Scroll bars ---
constexpr float bar_width = 16;
// the bar's first column, towards the content, and the trough, whose gradient
// goes across the bar
constexpr Shade trough_edge{.light = hex(0xDBDBDB), .dark = hex(0x4A4E4F)};
constexpr Shade trough_from{.light = hex(0xE9E9E9), .dark = hex(0x565A5B)};
constexpr Shade trough_to{.light = hex(0xFEFEFE), .dark = hex(0x888D8F)};
constexpr float thumb_thickness = 9;
constexpr float thumb_end_inset = 3;
constexpr Shade thumb_line{.light = hex(0x828282), .dark = hex(0x000000)};
// a thumb's two ends of its gradient, across the bar too
struct ThumbShade {
  Shade from;
  Shade to;
};
constexpr ThumbShade thumb_rest{
    .from = {.light = hex(0xDADADA), .dark = hex(0x464A4B)},
    .to = {.light = hex(0xD2D2D2), .dark = hex(0x3E4243)}};
constexpr ThumbShade thumb_hover{
    .from = {.light = hex(0xC2C2C2), .dark = hex(0x303233)},
    .to = {.light = hex(0xCACACA), .dark = hex(0x383A3B)}};
constexpr ThumbShade thumb_pressed{
    .from = {.light = hex(0xC6C6C6), .dark = hex(0x343637)},
    .to = {.light = hex(0xC6C6C6), .dark = hex(0x343637)}};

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

// A tab in its part \a rect of the bar, which leaves a gap to the next one.
gfx::Rect tab_in(const gfx::Rect& rect, Border side) {
  const bool upright = side == Border::left || side == Border::right;
  return inset_sides(rect, tab_gap, upright ? Border::bottom : Border::right);
}

void draw_tab(DrawContext& context, const gfx::Rect& tab,
              const gfx::Color& fill, Border side) {
  const BorderFlags borders =
      ngui::look::all_borders & ~BorderFlags(page_side(side));
  draw_box(context.canvas,
           {.rect = tab, .radii = radii_of(corner_radius, borders)},
           plain_face(fill), plain_line(page_line.for_palette(context.palette)),
           borders);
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

// A scroll bar without its first column.
gfx::Rect trough_in(const gfx::Rect& rect, layout::Orientation orientation) {
  return inset_sides(rect, line_width,
                     orientation == layout::Orientation::horizontal
                         ? Border::top
                         : Border::left);
}

}  // namespace

// --- Progress bars ---

void GreybirdControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          const gfx::Color& bar_color,
                                          float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  const gfx::RRect shape{.rect = bar,
                         .radii = gfx::Radii::uniform(progress_radius)};
  draw_box(context.canvas, shape,
           plain_face(progress_trough.for_palette(palette)),
           plain_line(border_shade.for_palette(palette)));
  // the filled part has a border of its own, over the other one but for the
  // left side
  gfx::RRect done = shape;
  done.rect.x0 = bar.x0 + line_width;
  done.rect.x1 = std::min(progress_position, bar.x1);
  draw_box(context.canvas, done,
           falling_face(toned(bar_color, progress_from),
                        toned(bar_color, progress_to)),
           plain_line(toned(bar_color, progress_line)));
}

// --- Tabs ---

void GreybirdControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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

void GreybirdControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (has_area(rect)) {
    // in the page's color and open to it
    draw_tab(context, tab_in(rect, side),
             page_fill.for_palette(context.palette), side);
  }
}

void GreybirdControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // up to the border of the page; the mouse over it changes only its label in
  // the theme
  if (has_area(rect)) {
    draw_tab(context,
             inset_sides(tab_in(rect, side), line_width, page_side(side)),
             context.palette.get(ColorRole::panel_background), side);
  }
}

void GreybirdControlLook::draw_tab_content_frame(DrawContext& context,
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
             plain_face(page_fill.for_palette(context.palette)),
             plain_line(page_line.for_palette(context.palette)), borders);
    context.canvas.restore();
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> GreybirdControlLook::tab_background(
    const Palette& palette) const {
  return page_fill.for_palette(palette);
}

// --- Frames and separators ---

void GreybirdControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      BorderStyle border_style,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             borders);
}

void GreybirdControlLook::draw_raised_border(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             borders);
}

void GreybirdControlLook::draw_group_frame(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           BorderFlags borders) const {
  // square and without a surface; widgets::GroupBox as a separator draws one
  // side
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             borders);
}

void GreybirdControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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

void GreybirdControlLook::draw_scroll_view_frame(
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
                     : border_shade.for_palette(context.palette),
             borders);
}

// --- Scroll bars ---

float GreybirdControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool GreybirdControlLook::has_scroll_bar_arrows() const { return false; }

void GreybirdControlLook::draw_scroll_bar_border(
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
  context.canvas.fill_rect(rect, {.color = trough_edge.for_palette(palette)});
  const gfx::Rect trough = trough_in(rect, orientation);
  if (has_area(trough)) {
    context.canvas.fill_rect(
        trough,
        across_paint(trough, orientation, trough_from.for_palette(palette),
                     trough_to.for_palette(palette)));
  }
}

void GreybirdControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void GreybirdControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the trough, whose ends only it knows
}

void GreybirdControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void GreybirdControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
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
  ThumbShade shade = thumb_rest;
  if (flags.has(ControlState::clicked)) {
    shade = thumb_pressed;
  } else if (flags.has(ControlState::hover)) {
    shade = thumb_hover;
  }
  context.canvas.fill_rrect(capsule_of(thumb),
                            {.color = thumb_line.for_palette(palette)});
  const gfx::Rect body = thumb.inset_by_copy(line_width, line_width);
  if (has_area(body)) {
    context.canvas.fill_rrect(
        capsule_of(body),
        across_paint(body, orientation, shade.from.for_palette(palette),
                     shade.to.for_palette(palette)));
  }
}

}  // namespace greybirdlook::details
