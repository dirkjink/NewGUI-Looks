// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnimbuslook/private/nimbus_drawing.hpp>

#include <libnimbuslook/private/nimbus_colors.hpp>
#include <libnimbuslook/private/nimbus_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace nimbuslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The size of the font the sizes were measured with.
constexpr float theme_font_size = 12;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
}

Theme theme_of(const Palette& palette) {
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  const auto get = [&](ColorRole role) {
    return over(palette.get(role), panel);
  };
  constexpr float half = 0.5F;
  return {.panel = panel,
          .text = get(ColorRole::panel_text),
          .base = get(ColorRole::document_background),
          .line = get(ColorRole::control_border),
          .focus = get(ColorRole::keyboard_navigation),
          .accent = get(ColorRole::menu_selected_background),
          .gray = get(ColorRole::shadow),
          .dark = panel.g < half};
}

gfx::Rect band_of(const gfx::Rect& rect, float thickness,
                  layout::Orientation orientation) {
  // on whole pixels: half a pixel would blur both of its edges
  const auto start = [](float from, float to, float thick) {
    return std::max(from, std::floor((from + to - thick) / 2));
  };
  if (orientation == layout::Orientation::horizontal) {
    const float thick = std::min(thickness, rect.height());
    const float y = start(rect.y0, rect.y1, thick);
    return {rect.x0, y, rect.x1, y + thick};
  }
  const float thick = std::min(thickness, rect.width());
  const float x = start(rect.x0, rect.x1, thick);
  return {x, rect.y0, x + thick, rect.y1};
}

gfx::Rect box_in(const gfx::Rect& rect, gfx::Size size, bool whole) {
  const float width = std::min(size.w, rect.width());
  const float height = std::min(size.h, rect.height());
  const auto half = [whole](float room) {
    return whole ? std::floor(room / 2) : room / 2;
  };
  const float x = rect.x0 + half(rect.width() - width);
  const float y = rect.y0 + half(rect.height() - height);
  return {x, y, x + width, y + height};
}

gfx::Rect inset_sides(const gfx::Rect& rect, float by, BorderFlags borders) {
  return {rect.x0 + (borders.has(Border::left) ? by : 0),
          rect.y0 + (borders.has(Border::top) ? by : 0),
          rect.x1 - (borders.has(Border::right) ? by : 0),
          rect.y1 - (borders.has(Border::bottom) ? by : 0)};
}

void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders, float thickness) {
  const gfx::Rect inner = inset_sides(rect, thickness, borders);
  if (has_area(rect)) {
    // the horizontal lines from side to side, the vertical ones between
    // them, so that no pixel is drawn twice
    const float top = std::min(inner.y0, rect.y1);
    const float bottom = std::max(inner.y1, top);
    fill(canvas, {rect.x0, rect.y0, rect.x1, top}, color);
    fill(canvas, {rect.x0, bottom, rect.x1, rect.y1}, color);
    const float left = std::min(inner.x0, rect.x1);
    fill(canvas, {rect.x0, top, left, bottom}, color);
    fill(canvas, {std::max(inner.x1, left), top, rect.x1, bottom}, color);
  }
  rect = inner;
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, paint);
  }
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  fill(canvas, rect, gfx::Paint{.color = color});
}

gfx::Paint face_paint(const gfx::Rect& rect, const Face& face, Border side) {
  // the first pixel has the first color
  constexpr float half = 0.5F;
  const bool level = side == Border::left;
  const gfx::Point start = level ? gfx::Point{rect.x0 + half, rect.y0}
                                 : gfx::Point{rect.x0, rect.y0 + half};
  const gfx::Point end =
      level ? gfx::Point{rect.x1, rect.y0} : gfx::Point{rect.x0, rect.y1};
  return {.gradient = gfx::LinearGradient{
              .p0 = start,
              .p1 = end,
              .stops = {{{.offset = 0, .color = face.start},
                         {.offset = face.second_at, .color = face.second},
                         {.offset = face.third_at, .color = face.third},
                         {.offset = 1, .color = face.end}}},
              .count = 4}};
}

gfx::Paint edge_paint(const gfx::Rect& rect, const Edge& edge) {
  return {.gradient =
              gfx::LinearGradient{.p0 = {rect.x0, rect.y0},
                                  .p1 = {rect.x0, rect.y1},
                                  .stops = {{{.offset = 0, .color = edge.start},
                                             {.offset = 1, .color = edge.end}}},
                                  .count = 2}};
}

gfx::Radii radii_of(BorderFlags borders, float radius) {
  const auto corner = [&](Border one, Border other) {
    return borders.has(one) && borders.has(other) ? radius : 0;
  };
  return {.tl = corner(Border::top, Border::left),
          .tr = corner(Border::top, Border::right),
          .br = corner(Border::bottom, Border::right),
          .bl = corner(Border::bottom, Border::left)};
}

void fill_round(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Radii& radii, const gfx::Paint& paint) {
  if (has_area(rect)) {
    canvas.fill_rrect({.rect = rect, .radii = radii}, paint);
  }
}

void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Paint& line,
              const gfx::Paint& inside, BorderFlags borders, float radius) {
  fill_round(canvas, rect, radii_of(borders, radius), line);
  rect = inset_sides(rect, line_width, borders);
  fill_round(canvas, rect,
             radii_of(borders, std::max(0.0F, radius - line_width)), inside);
}

void draw_surface(gfx::Canvas& canvas, gfx::Rect& rect, const Skin& skin,
                  BorderFlags borders, float radius) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect inside = inset_sides(rect, line_width, borders);
  draw_box(canvas, rect, edge_paint(rect, skin.edge),
           has_area(inside) ? face_paint(inside, skin.face) : gfx::Paint{},
           borders, radius);
}

void draw_ring(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, BorderFlags borders, float radius) {
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (!has_area(rect) || !has_area(inner)) {
    return;
  }
  canvas.fill_ring(
      {.rect = rect, .radii = radii_of(borders, radius)},
      {.rect = inner,
       .radii = radii_of(borders, std::max(0.0F, radius - line_width))},
      {.color = color});
}

void draw_focus(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                BorderFlags borders, float radius) {
  constexpr float faint = 0.37F;
  if (!has_area(rect)) {
    return;
  }
  draw_ring(canvas, inset_sides(rect, -2 * line_width, borders),
            theme.focus.with_alpha(faint), borders, radius + (2 * line_width));
  draw_ring(canvas, inset_sides(rect, -line_width, borders), theme.focus,
            borders, radius + line_width);
}

void draw_below(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                bool down, float radius) {
  constexpr float shadow = 0.15F;
  constexpr float light = 0.6F;
  fill_round(canvas, rect.offset_by_copy(0, line_width),
             gfx::Radii::uniform(radius),
             {.color = down ? theme.light(light) : hex(0x000000, shadow)});
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                gfx::Size size) {
  if (!has_area(rect) || !(size.w > 0) || !(size.h > 0)) {
    return;
  }
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const bool across =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  // a diagonal one has two sides of the same length
  const float wide = upright ? size.w : size.h;
  const float high = across ? size.w : size.h;
  // where there is less room it is smaller
  const float part =
      std::min({1.0F, rect.width() / wide, rect.height() / high});
  if (!(size.h * part >= 1) || !std::isfinite(part)) {
    return;
  }
  const gfx::Rect box = box_in(rect, {wide * part, high * part}, false);
  const gfx::Point middle{(box.x0 + box.x1) / 2, (box.y0 + box.y1) / 2};
  std::array<gfx::Point, 3> points{gfx::Point{box.x0, box.y0},
                                   gfx::Point{box.x1, box.y0},
                                   gfx::Point{box.x1, box.y1}};
  switch (direction) {
    case ArrowDirection::up:
      points = {gfx::Point{middle.x, box.y0}, gfx::Point{box.x1, box.y1},
                gfx::Point{box.x0, box.y1}};
      break;
    case ArrowDirection::down:
      points = {gfx::Point{box.x0, box.y0}, gfx::Point{box.x1, box.y0},
                gfx::Point{middle.x, box.y1}};
      break;
    case ArrowDirection::left:
      points = {gfx::Point{box.x1, box.y0}, gfx::Point{box.x1, box.y1},
                gfx::Point{box.x0, middle.y}};
      break;
    case ArrowDirection::right:
      points = {gfx::Point{box.x0, box.y0}, gfx::Point{box.x1, middle.y},
                gfx::Point{box.x0, box.y1}};
      break;
    case ArrowDirection::left_up:
      points[2] = {box.x0, box.y1};
      break;
    case ArrowDirection::right_up:
      break;
    case ArrowDirection::right_down:
      points[0] = {box.x0, box.y1};
      break;
    case ArrowDirection::left_down:
      points[1] = {box.x0, box.y1};
      break;
  }
  canvas.fill_convex_polygon(points, {.color = color});
}

void draw_check(gfx::Canvas& canvas, const gfx::Point& origin, float unit,
                const gfx::Color& color) {
  // the short stroke down to the right, and the long one up from its end
  constexpr auto short_stroke = std::to_array<gfx::Point>(
      {{0.0F, 5.0F}, {2.0F, 5.0F}, {3.7F, 7.9F}, {3.05F, 10.0F}});
  constexpr auto long_stroke = std::to_array<gfx::Point>({{6.7F, 0.0F},
                                                          {8.9F, 0.0F},
                                                          {3.95F, 10.0F},
                                                          {3.05F, 10.0F},
                                                          {3.2F, 8.0F}});
  if (!(unit > 0) || !std::isfinite(unit)) {
    return;
  }
  const auto draw = [&](auto points) {
    for (gfx::Point& point : points) {
      point = {origin.x + (point.x * unit), origin.y + (point.y * unit)};
    }
    canvas.fill_convex_polygon(points, {.color = color});
  };
  draw(short_stroke);
  draw(long_stroke);
}

}  // namespace nimbuslook::details
