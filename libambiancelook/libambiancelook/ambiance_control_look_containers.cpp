// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libambiancelook/private/ambiance_colors.hpp>
#include <libambiancelook/private/ambiance_control_look.hpp>
#include <libambiancelook/private/ambiance_drawing.hpp>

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

// The look Ambiance's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/ambiance-look.md.

namespace ambiancelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr gfx::Color page_fill = hex(0xF2F1F0);
constexpr float page_radius = 3;
constexpr Face tab_face = falling_face(hex(0xFEFEFE), page_fill);
constexpr gfx::Color tab_line = hex(0xCAC8C5);
// the line after a tab that is not selected, which fades towards the bar's
// outer edge
constexpr gfx::Color tab_separator_from = page_fill;
constexpr gfx::Color tab_separator_to = hex(0xDDDAD8);

// --- Progress bars ---
constexpr float progress_height = 8;
constexpr Face progress_trough = falling_face(hex(0xD3D3D3), hex(0xE1E1E1));
constexpr Line progress_trough_line{
    .side = hex(0xC3C3C3), .top = hex(0xBDBDBD), .bottom = hex(0xCFCFCF)};
constexpr Tint progress_from{
    .own = hex(0xF47F4F), .tone = {.lightness = 1.042F, .saturation = 1.038F}};
constexpr Tint progress_to{.own = hex(0xE86C3A),
                           .tone = {.lightness = 0.935F, .saturation = 0.93F}};
constexpr Tint progress_line{
    .own = hex(0xC25529), .tone = {.lightness = 0.758F, .saturation = 0.766F}};

// --- Scroll bars ---
constexpr float bar_width = 12;
// the thumb at the bar's outer edge, narrow until the mouse is over it
constexpr float thumb_narrow = 5;
constexpr float thumb_wide = 10;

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

// The radii of a shape rounded by \a radius at \a side.
gfx::Radii radii_at(Border side, float radius) {
  const auto at = [&](Border one, Border other) {
    return side == one || side == other ? radius : 0.0F;
  };
  return {.tl = at(Border::top, Border::left),
          .tr = at(Border::top, Border::right),
          .br = at(Border::bottom, Border::right),
          .bl = at(Border::bottom, Border::left)};
}

}  // namespace

// --- Progress bars ---

void AmbianceControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          const gfx::Color& bar_color,
                                          float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  draw_box(context.canvas, capsule_of(bar), progress_trough,
           progress_trough_line);
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (has_area(done)) {
    draw_box(
        context.canvas, capsule_of(done),
        falling_face(progress_from.of(bar_color), progress_to.of(bar_color)),
        plain_line(progress_line.of(bar_color)));
  }
}

// --- Tabs ---

void AmbianceControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags /*borders*/,
                                         BorderStyle /*border_style*/,
                                         Border side) const {
  // the bar has no surface; beside it the page's border goes on, below the
  // selected tab too
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, page_line, page_side(side));
}

void AmbianceControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  const Border page = page_side(side);
  const gfx::Rect tab = inset_sides(rect, line_width, page);
  if (!has_area(rect) || !has_area(tab)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Radii radii = radii_at(side, corner_radius);
  canvas.fill_rrect({.rect = tab, .radii = radii}, {.color = tab_line});
  const gfx::Rect inside = inset_sides(
      tab, line_width, ngui::look::all_borders & ~BorderFlags(page));
  if (has_area(inside)) {
    canvas.fill_rrect({.rect = inside, .radii = inner_radii(radii, line_width)},
                      to_page_paint(inside, side, tab_face.from, tab_face.to));
  }
}

void AmbianceControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t selected, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // the mouse over it changes nothing; the selected tab has its own border
  gfx::Rect line = inset_sides(rect, line_width, page_side(side));
  if (!has_area(rect) || !has_area(line) || index + 1 == selected) {
    return;
  }
  if (side == Border::left || side == Border::right) {
    line.y0 = std::max(line.y0, line.y1 - line_width);
  } else {
    line.x0 = std::max(line.x0, line.x1 - line_width);
  }
  context.canvas.fill_rect(
      line, to_page_paint(line, side, tab_separator_from, tab_separator_to));
}

void AmbianceControlLook::draw_tab_content_frame(DrawContext& context,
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
    draw_box(context.canvas,
             {.rect = rect, .radii = radii_of(page_radius, borders)},
             std::nullopt, plain_line(page_line), borders);
    context.canvas.restore();
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> AmbianceControlLook::tab_background(
    const Palette& /*palette*/) const {
  return page_fill;
}

// --- Frames and separators ---

void AmbianceControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      BorderStyle border_style,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, page_line, borders);
}

void AmbianceControlLook::draw_raised_border(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags borders) const {
  // nothing of the kind is raised in the theme: its plain border
  draw_lines(context.canvas, rect, page_line, borders);
}

void AmbianceControlLook::draw_group_frame(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           BorderFlags borders) const {
  // without a surface; widgets::GroupBox as a separator draws one side
  draw_lines(context.canvas, rect, page_line, borders);
}

void AmbianceControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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

void AmbianceControlLook::draw_scroll_view_frame(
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

float AmbianceControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool AmbianceControlLook::has_scroll_bar_arrows() const { return false; }

void AmbianceControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // the theme's bars lie on what they scroll and have no trough
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::panel_background)});
  }
}

void AmbianceControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void AmbianceControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew it
}

void AmbianceControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void AmbianceControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  const bool pressed = flags.has(ControlState::clicked);
  const float thickness =
      pressed || flags.has(ControlState::hover) ? thumb_wide : thumb_narrow;
  // a square band at the right or below
  gfx::Rect thumb = rect;
  if (orientation == layout::Orientation::horizontal) {
    thumb.y0 = std::max(rect.y0, rect.y1 - thickness);
  } else {
    thumb.x0 = std::max(rect.x0, rect.x1 - thickness);
  }
  const Palette& palette = context.palette;
  context.canvas.fill_rect(
      thumb, {.color = pressed ? accent_of(palette)
                               : palette.get(ColorRole::scroll_bar_thumb)});
}

}  // namespace ambiancelook::details
