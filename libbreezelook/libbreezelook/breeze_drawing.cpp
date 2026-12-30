// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbreezelook/private/breeze_drawing.hpp>

#include <libbreezelook/private/breeze_colors.hpp>
#include <libbreezelook/private/breeze_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <span>

namespace breezelook::details {

namespace {

// The theme's font: 10 pt at 96 dpi
constexpr float theme_font_size = 10.0F * 96 / 72;

// The check mark in a box of 16
constexpr float check_box_size = 16;
constexpr auto check_points =
    std::to_array<gfx::Point>({{3.35F, 7.35F}, {7, 11}, {13.15F, 4.85F}});
constexpr float check_stroke = 2;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ngui::look::ColorRole::control_highlight);
}

gfx::RRect capsule_of(const gfx::Rect& rect) {
  const float radius =
      std::max(0.0F, std::min(rect.width(), rect.height()) / 2);
  return {.rect = rect, .radii = gfx::Radii::uniform(radius)};
}

void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape,
              const std::optional<gfx::Color>& fill, const gfx::Color& line,
              BorderFlags borders) {
  if (!has_area(shape.rect)) {
    return;
  }
  const gfx::RRect inner{.rect = inset_sides(shape.rect, line_width, borders),
                         .radii = inner_radii(shape.radii, line_width)};
  if (!has_area(inner.rect)) {
    canvas.fill_rrect(shape, {.color = line});
    return;
  }
  if (fill.has_value()) {
    // the border's color below all of it: a ring beside the surface would
    // leave a seam
    canvas.fill_rrect(shape, {.color = line});
    canvas.fill_rrect(inner, {.color = *fill});
  } else {
    canvas.fill_ring(shape, inner, {.color = line});
  }
}

void draw_groove(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& fill, const gfx::Color& line) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect surface = rect.inset_by_copy(line_width / 2, line_width / 2);
  const gfx::Rect inner = rect.inset_by_copy(line_width, line_width);
  if (!has_area(surface) || !has_area(inner)) {
    canvas.fill_rrect(capsule_of(rect), {.color = fill});
    return;
  }
  canvas.fill_rrect(capsule_of(surface), {.color = fill});
  canvas.fill_ring(capsule_of(rect), capsule_of(inner), {.color = line});
}

void draw_filled_groove(DrawContext& context, const gfx::Rect& rect,
                        const gfx::Color& color) {
  constexpr float strength = 0.7F;
  draw_groove(
      context.canvas, rect,
      over(color.with_alpha(strength),
           context.palette.get(ngui::look::ColorRole::panel_background)),
      color.with_alpha(border_shade.amount));
}

void draw_stroke(gfx::Canvas& canvas, std::span<const gfx::Point> points,
                 float width, const gfx::Color& color) {
  if (points.empty()) {
    return;
  }
  canvas.stroke_polyline(points, false,
                         {.color = color, .stroke_width = width});
  const float radius = width / 2;
  for (const gfx::Point& end : {points.front(), points.back()}) {
    canvas.fill_ellipse(
        {end.x - radius, end.y - radius, end.x + radius, end.y + radius},
        {.color = color});
  }
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half) {
  const gfx::Rect box = square_in(rect, 2 * half);
  if (!has_area(box)) {
    return;
  }
  const float x = (box.x0 + box.x1) / 2;
  const float y = (box.y0 + box.y1) / 2;
  const float wide = box.width() / 2;
  const float high = wide / 2;
  std::array<gfx::Point, 3> points{};
  switch (direction) {
    case ArrowDirection::left:
      points = {{{x + high, y - wide}, {x - high, y}, {x + high, y + wide}}};
      break;
    case ArrowDirection::right:
      points = {{{x - high, y - wide}, {x + high, y}, {x - high, y + wide}}};
      break;
    case ArrowDirection::up:
      points = {{{x - wide, y + high}, {x, y - high}, {x + wide, y + high}}};
      break;
    case ArrowDirection::down:
      points = {{{x - wide, y - high}, {x, y + high}, {x + wide, y - high}}};
      break;
    case ArrowDirection::left_up:
      points = {
          {{x - high, y + high}, {x - high, y - high}, {x + high, y - high}}};
      break;
    case ArrowDirection::right_up:
      points = {
          {{x - high, y - high}, {x + high, y - high}, {x + high, y + high}}};
      break;
    case ArrowDirection::right_down:
      points = {
          {{x + high, y - high}, {x + high, y + high}, {x - high, y + high}}};
      break;
    case ArrowDirection::left_down:
      points = {
          {{x + high, y + high}, {x - high, y + high}, {x - high, y - high}}};
      break;
  }
  draw_stroke(canvas, points, line_width, color);
}

void draw_check_mark(gfx::Canvas& canvas, const gfx::Rect& box,
                     const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  const float unit = box.width() / check_box_size;
  std::array<gfx::Point, check_points.size()> points{};
  std::ranges::transform(
      check_points, points.begin(), [&](const gfx::Point& point) {
        return gfx::Point{box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
      });
  // its ends are cut off square, unlike those of the arrows
  canvas.stroke_polyline(points, false,
                         {.color = color, .stroke_width = check_stroke * unit});
}

}  // namespace breezelook::details
