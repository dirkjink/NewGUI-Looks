// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmintlook/private/mint_drawing.hpp>

#include <libmintlook/private/mint_colors.hpp>
#include <libmintlook/private/mint_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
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

namespace mintlook::details {

namespace {

// The theme's font: 10 pt at 96 dpi
constexpr float theme_font_size = 10.0F * 96 / 72;

// The check mark in a box of 16
constexpr float check_box_size = 16;
constexpr auto check_points =
    std::to_array<gfx::Point>({{4.2F, 7.2F}, {7, 10}, {11.7F, 5.3F}});
constexpr float check_stroke = 2;

// The frame of the focus: dashes of 2 with gaps of 1
constexpr Ink focus_ink{0.2F};
constexpr float dash = 2;
constexpr float dash_step = 3;
// more dashes than any screen shows; a longer side goes on without gaps
constexpr float most_dashes = 4096;

// The width of an arrow's line
constexpr float arrow_stroke = 2;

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

void draw_focus_frame(DrawContext& context, const gfx::Rect& rect) {
  const gfx::Rect inner = rect.inset_by_copy(line_width, line_width);
  if (!has_area(rect) || !has_area(inner)) {
    return;
  }
  const gfx::Paint paint{.color = focus_ink.translucent(context.palette)};
  // the corners stay open, which rounds them
  const auto dashes = [](float from, float to, const auto& draw_dash) {
    if ((to - from) / dash_step > most_dashes) {
      draw_dash(from, to);
      return;
    }
    const auto count = static_cast<int>(std::ceil((to - from) / dash_step));
    for (int i = 0; i < count; i++) {
      const float at = from + (static_cast<float>(i) * dash_step);
      draw_dash(at, std::min(at + dash, to));
    }
  };
  gfx::Canvas& canvas = context.canvas;
  dashes(inner.x0, inner.x1, [&](float from, float to) {
    canvas.fill_rect({from, rect.y0, to, inner.y0}, paint);
    canvas.fill_rect({from, inner.y1, to, rect.y1}, paint);
  });
  dashes(inner.y0, inner.y1, [&](float from, float to) {
    canvas.fill_rect({rect.x0, from, inner.x0, to}, paint);
    canvas.fill_rect({inner.x1, from, rect.x1, to}, paint);
  });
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
  draw_stroke(canvas, points, arrow_stroke, color);
}

void draw_cross(gfx::Canvas& canvas, const gfx::Rect& box, float width,
                const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  const auto falling =
      std::to_array<gfx::Point>({{box.x0, box.y0}, {box.x1, box.y1}});
  const auto rising =
      std::to_array<gfx::Point>({{box.x0, box.y1}, {box.x1, box.y0}});
  const gfx::Paint paint{.color = color, .stroke_width = width};
  canvas.stroke_polyline(falling, false, paint);
  canvas.stroke_polyline(rising, false, paint);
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

}  // namespace mintlook::details
