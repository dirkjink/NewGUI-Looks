// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libclearlookslook/private/clearlooks_colors.hpp>
#include <libclearlookslook/private/clearlooks_control_look.hpp>
#include <libclearlookslook/private/clearlooks_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Clearlooks's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/clearlooks-look.md.

namespace clearlookslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr gfx::Color page_fill = hex(0xF2F1F0);
constexpr float page_radius = 3;
constexpr float tab_radius = 2;
constexpr gfx::Color tab_line = hex(0xADAAA7);
constexpr Face tab_face = falling_face(hex(0xFCFCFC), page_fill);
// the cap of the selected tab: its first row, a gradient, its last row
constexpr float cap_height = 5;
constexpr Tint cap_line{.own = hex(0x4B6E9B),
                        .tone = {.lightness = 0.655F, .saturation = 0.666F}};
constexpr Tint cap_from{.own = hex(0xADC9EB),
                        .tone = {.lightness = 1.162F, .saturation = 1.164F}};
constexpr Tint cap_to{.own = hex(0x99B9E3),
                      .tone = {.lightness = 1.083F, .saturation = 1.09F}};
constexpr Tint cap_last{.own = hex(0x85A3C9),
                        .tone = {.lightness = 0.952F, .saturation = 0.74F}};
// the others begin this much lower
constexpr float tab_drop = 3;
constexpr gfx::Color other_first = hex(0xF6F5F5);
constexpr Face other_face =
    glossy_face(hex(0xE6E4E3), {.above = hex(0xDBDAD8), .below = hex(0xD6D4D2)},
                hex(0xCFCDCA));

// --- Progress bars ---
constexpr float progress_height = 18;
constexpr float progress_radius = 3;
constexpr gfx::Color progress_trough = hex(0xD6D4D2);
constexpr gfx::Color progress_trough_line = hex(0x918E8C);
constexpr gfx::Color progress_edge = hex(0xF8F7F7);
constexpr Tint progress_line{
    .own = hex(0x6688B2), .tone = {.lightness = 0.798F, .saturation = 0.633F}};
constexpr Tint progress_from{
    .own = hex(0xA3C1E7), .tone = {.lightness = 1.123F, .saturation = 1.123F}};
constexpr Tint progress_above{
    .own = hex(0x9ABBE3), .tone = {.lightness = 1.085F, .saturation = 1.084F}};
constexpr Tint progress_below{
    .own = hex(0x94B6E0), .tone = {.lightness = 1.06F, .saturation = 1.055F}};
constexpr Tint progress_to{.own = hex(0x8FB1DD),
                           .tone = {.lightness = 1.037F, .saturation = 1.023F}};
// darker stripes lean over the filled part, as wide as the gaps between them
constexpr float stripe_width = 17;
constexpr float stripe_start = 1;
constexpr gfx::Color stripe_shade{0, 0, 0, 0.055F};
// a wider bar has none: they would be too many to draw
constexpr float widest_striped = 8192;

// --- Scroll bars ---
constexpr float bar_width = 16;
constexpr float bar_button_radius = 3;
constexpr gfx::Color trough = hex(0xD5D3D1);
constexpr gfx::Color trough_line = hex(0xA29E9B);
constexpr gfx::Color arrow_line = hex(0x888481);
constexpr gfx::Color arrow_disabled_line = hex(0xA9A5A2);
constexpr Face arrow_face =
    glossy_face(hex(0xFCFCFB), {.above = hex(0xF2F2F1), .below = hex(0xEAE9E8)},
                hex(0xE2E1DF));
constexpr Face arrow_pressed =
    glossy_face(hex(0xD8D6D4), {.above = hex(0xCECBC9), .below = hex(0xC8C6C3)},
                hex(0xC3C0BE));
constexpr Tint thumb_line{.own = hex(0x5982B6),
                          .tone = {.lightness = 0.772F, .saturation = 0.745F}};
constexpr Tint thumb_grips{.own = hex(0x728295),
                           .tone = {.lightness = 0.749F, .saturation = 0.271F}};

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

// The part of \a rect whose distance from \a side is \a from to \a to.
gfx::Rect strip_of(const gfx::Rect& rect, Border side, float from, float to) {
  switch (side) {
    case Border::top:
      return {rect.x0, std::min(rect.y0 + from, rect.y1), rect.x1,
              std::min(rect.y0 + to, rect.y1)};
    case Border::bottom:
      return {rect.x0, std::max(rect.y1 - to, rect.y0), rect.x1,
              std::max(rect.y1 - from, rect.y0)};
    case Border::left:
      return {std::min(rect.x0 + from, rect.x1), rect.y0,
              std::min(rect.x0 + to, rect.x1), rect.y1};
    case Border::right:
      return {std::max(rect.x1 - to, rect.x0), rect.y0,
              std::max(rect.x1 - from, rect.x0), rect.y1};
  }
  return rect;
}

// Fills \a rect with a gradient that begins at \a side.
void fill_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
               Border side) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, face_paint(rect, face, side));
  }
}

// The sides of a tab at \a side of its page: where it begins and ends along the
// bar.
struct TabEnds {
  Border start;
  Border end;
};

TabEnds ends_of(Border side) {
  if (side == Border::left || side == Border::right) {
    return {.start = Border::top, .end = Border::bottom};
  }
  return {.start = Border::left, .end = Border::right};
}

// The side a bar's gloss begins at.
Border gloss_side(layout::Orientation orientation) {
  return orientation == layout::Orientation::horizontal ? Border::top
                                                        : Border::left;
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

void ClearlooksControlLook::draw_status_bar(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            const gfx::Color& bar_color,
                                            float progress_position) const {
  // with a row of light below it
  gfx::Rect bar = band_of(rect, progress_height + line_width,
                          layout::Orientation::horizontal);
  bar.y1 -= line_width;
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Radii radii = gfx::Radii::uniform(progress_radius);
  canvas.fill_rrect({.rect = bar.offset_by_copy(0, line_width), .radii = radii},
                    {.color = progress_edge});
  draw_box(canvas, {.rect = bar, .radii = radii}, plain_face(progress_trough),
           plain_line(progress_trough_line));
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (!has_area(done)) {
    return;
  }
  draw_box(canvas, {.rect = done, .radii = radii},
           glossy_face(progress_from.of(bar_color),
                       {.above = progress_above.of(bar_color),
                        .below = progress_below.of(bar_color)},
                       progress_to.of(bar_color)),
           plain_line(progress_line.of(bar_color)));
  const gfx::Rect inside = done.inset_by_copy(line_width, line_width);
  if (!has_area(inside) || inside.width() > widest_striped) {
    return;
  }
  canvas.save();
  canvas.clip_rect(inside);
  const float lean = inside.height();
  const auto count =
      static_cast<int>(std::ceil((inside.width() + lean) / (2 * stripe_width)));
  for (int i = 0; i < count; i++) {
    const float x =
        inside.x0 + stripe_start + (static_cast<float>(i) * 2 * stripe_width);
    const auto stripe =
        std::to_array<gfx::Point>({{x, inside.y1},
                                   {x + lean, inside.y0},
                                   {x + lean + stripe_width, inside.y0},
                                   {x + stripe_width, inside.y1}});
    canvas.fill_convex_polygon(stripe, {.color = stripe_shade});
  }
  canvas.restore();
}

// --- Tabs ---

void ClearlooksControlLook::draw_tab_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/,
    BorderStyle /*border_style*/, Border side) const {
  // the border goes around bar and page, and between them
  if (has_area(rect)) {
    draw_box(context.canvas,
             {.rect = rect, .radii = radii_at(side, page_radius)},
             plain_face(page_fill), plain_line(page_line));
  }
}

void ClearlooksControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // inside the bar's border, and open to the page
  const gfx::Rect tab = inset_sides(rect, line_width, side);
  if (!has_area(rect) || !has_area(tab)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color accent = accent_of(context.palette);
  const gfx::RRect shape{.rect = tab, .radii = radii_at(side, tab_radius)};
  canvas.fill_rrect(shape, {.color = tab_line});
  canvas.save();
  canvas.clip_rect(strip_of(tab, side, 0, line_width));
  canvas.fill_rrect(shape, {.color = cap_line.of(accent)});
  canvas.restore();

  const auto [start, end] = ends_of(side);
  const gfx::Rect inside =
      inset_sides(tab, line_width, BorderFlags(start) | end);
  constexpr float cap_end = cap_height - line_width;
  fill_face(canvas, strip_of(inside, side, line_width, cap_end),
            falling_face(cap_from.of(accent), cap_to.of(accent)), side);
  fill_face(canvas, strip_of(inside, side, cap_end, cap_height),
            plain_face(cap_last.of(accent)), side);
  const float depth = side == Border::left || side == Border::right
                          ? inside.width()
                          : inside.height();
  fill_face(canvas, strip_of(inside, side, cap_height, depth), tab_face, side);
}

void ClearlooksControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t selected, std::int32_t first,
    std::int32_t /*last*/) const {
  // the mouse over it changes nothing; between the bar's border and the page's
  const gfx::Rect tab =
      inset_sides(inset_sides(rect, line_width + tab_drop, side), line_width,
                  page_side(side));
  if (!has_area(rect) || !has_area(tab)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rrect({.rect = tab, .radii = radii_at(side, tab_radius)},
                    {.color = tab_line});
  // two tabs share the line between them; the selected one has its own
  const auto [start, end] = ends_of(side);
  BorderFlags lines = side;
  if (index == first) {
    lines = lines | start;
  }
  if (index + 1 != selected) {
    lines = lines | end;
  }
  const gfx::Rect inside = inset_sides(tab, line_width, lines);
  fill_face(canvas, inside, other_face, side);
  fill_face(canvas, strip_of(inside, side, 0, line_width),
            plain_face(other_first), side);
}

void ClearlooksControlLook::draw_tab_content_frame(DrawContext& context,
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

std::optional<gfx::Color> ClearlooksControlLook::tab_background(
    const Palette& /*palette*/) const {
  return page_fill;
}

// --- Frames and separators ---

void ClearlooksControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        BorderStyle border_style,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, page_line, borders);
}

void ClearlooksControlLook::draw_raised_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags borders) const {
  // nothing of the kind is raised in the theme: its plain border
  draw_lines(context.canvas, rect, page_line, borders);
}

void ClearlooksControlLook::draw_group_frame(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             BorderFlags borders) const {
  // without a surface; widgets::GroupBox as a separator draws one side
  draw_lines(context.canvas, rect, page_line, borders);
}

void ClearlooksControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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

void ClearlooksControlLook::draw_scroll_view_frame(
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

float ClearlooksControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool ClearlooksControlLook::has_scroll_bar_arrows() const { return true; }

void ClearlooksControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const BorderFlags sides = orientation == layout::Orientation::horizontal
                                ? BorderFlags(Border::top) | Border::bottom
                                : BorderFlags(Border::left) | Border::right;
  draw_box(context.canvas, {.rect = rect, .radii = {}}, plain_face(trough),
           plain_line(trough_line), sides);
}

void ClearlooksControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void ClearlooksControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the trough
}

void ClearlooksControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // round at the end of the bar, where the window shows beside it
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const bool to_end =
      direction == ArrowDirection::right || direction == ArrowDirection::down;
  Border outer = to_end ? Border::bottom : Border::top;
  if (horizontal) {
    outer = to_end ? Border::right : Border::left;
  }
  const bool disabled = flags.has(ControlState::disabled);
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rect(rect, {.color = palette.get(ColorRole::panel_background)});
  const gfx::Radii radii = radii_at(outer, bar_button_radius);
  canvas.fill_rrect({.rect = rect, .radii = radii},
                    {.color = disabled ? arrow_disabled_line : arrow_line});
  if (const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
      has_area(inside)) {
    canvas.fill_rrect(
        {.rect = inside, .radii = inner_radii(radii, line_width)},
        face_paint(inside, down && !disabled ? arrow_pressed : arrow_face,
                   gloss_side(orientation)));
  }
  draw_arrow(canvas, rect, direction,
             disabled ? disabled_text : palette.get(ColorRole::control_text),
             scaled(2 * arrow_half, context.text) / 2);
}

void ClearlooksControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // as wide as the bar; the mouse changes nothing
  const gfx::Color accent = accent_of(context.palette);
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, thumb_line.of(accent),
             ngui::look::all_borders);
  fill_face(context.canvas, inside, accent_face(accent),
            gloss_side(orientation));
  draw_grips(context.canvas, rect, orientation, thumb_grips.of(accent));
}

}  // namespace clearlookslook::details
