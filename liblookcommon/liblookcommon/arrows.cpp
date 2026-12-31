// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/arrows.hpp>

#include <liblookcommon/drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <string_view>

namespace lookcommon {

namespace gfx = ngui::gfx;
using ngui::look::ArrowDirection;

namespace {

bool is_upright(ArrowDirection direction) {
  return direction == ArrowDirection::up || direction == ArrowDirection::down;
}

bool is_level(ArrowDirection direction) {
  return direction == ArrowDirection::left ||
         direction == ArrowDirection::right;
}

// Whether the tip is above or left of the base.
bool has_tip_first(ArrowDirection direction) {
  return direction == ArrowDirection::up || direction == ArrowDirection::left;
}

// One line of an arrow with a tip, \a i lines from it.
gfx::Rect tipped_line(const gfx::Rect& box, ArrowDirection direction,
                      float depth, float i, float tip) {
  const float from = depth - 1 - i;
  const float to = depth - 1 + tip + i;
  switch (direction) {
    case ArrowDirection::up:
      return {box.x0 + from, box.y0 + i, box.x0 + to, box.y0 + i + 1};
    case ArrowDirection::down:
      return {box.x0 + from, box.y1 - i - 1, box.x0 + to, box.y1 - i};
    case ArrowDirection::left:
      return {box.x0 + i, box.y0 + from, box.x0 + i + 1, box.y0 + to};
    case ArrowDirection::right:
      return {box.x1 - i - 1, box.y0 + from, box.x1 - i, box.y0 + to};
    case ArrowDirection::left_up:
      return {box.x0, box.y0 + i, box.x1 - i, box.y0 + i + 1};
    case ArrowDirection::right_up:
      return {box.x0 + i, box.y0 + i, box.x1, box.y0 + i + 1};
    case ArrowDirection::right_down:
      return {box.x0 + i, box.y1 - i - 1, box.x1, box.y1 - i};
    case ArrowDirection::left_down:
      return {box.x0, box.y1 - i - 1, box.x1 - i, box.y1 - i};
  }
  return {};
}

}  // namespace

std::array<gfx::Point, 3> arrow_angle(const gfx::Rect& box,
                                      ArrowDirection direction, float wide,
                                      float high) {
  const float x = (box.x0 + box.x1) / 2;
  const float y = (box.y0 + box.y1) / 2;
  switch (direction) {
    case ArrowDirection::left:
      return {{{x + high, y - wide}, {x - high, y}, {x + high, y + wide}}};
    case ArrowDirection::right:
      return {{{x - high, y - wide}, {x + high, y}, {x - high, y + wide}}};
    case ArrowDirection::up:
      return {{{x - wide, y + high}, {x, y - high}, {x + wide, y + high}}};
    case ArrowDirection::down:
      return {{{x - wide, y - high}, {x, y + high}, {x + wide, y - high}}};
    case ArrowDirection::left_up:
      return {
          {{x - high, y + high}, {x - high, y - high}, {x + high, y - high}}};
    case ArrowDirection::right_up:
      return {
          {{x - high, y - high}, {x + high, y - high}, {x + high, y + high}}};
    case ArrowDirection::right_down:
      return {
          {{x + high, y - high}, {x + high, y + high}, {x - high, y + high}}};
    case ArrowDirection::left_down:
      return {
          {{x + high, y + high}, {x - high, y + high}, {x - high, y - high}}};
  }
  return {};
}

std::array<gfx::Point, 3> arrow_points(const gfx::Rect& box,
                                       ArrowDirection direction) {
  const gfx::Point middle{(box.x0 + box.x1) / 2, (box.y0 + box.y1) / 2};
  const gfx::Point left_top{box.x0, box.y0};
  const gfx::Point right_top{box.x1, box.y0};
  const gfx::Point right_bottom{box.x1, box.y1};
  const gfx::Point left_bottom{box.x0, box.y1};
  switch (direction) {
    case ArrowDirection::left:
      return {right_top, right_bottom, {box.x0, middle.y}};
    case ArrowDirection::right:
      return {left_top, {box.x1, middle.y}, left_bottom};
    case ArrowDirection::up:
      return {{{middle.x, box.y0}, right_bottom, left_bottom}};
    case ArrowDirection::down:
      return {left_top, right_top, {middle.x, box.y1}};
    case ArrowDirection::left_up:
      return {left_top, right_top, left_bottom};
    case ArrowDirection::right_up:
      return {left_top, right_top, right_bottom};
    case ArrowDirection::right_down:
      return {left_bottom, right_top, right_bottom};
    case ArrowDirection::left_down:
      return {left_top, left_bottom, right_bottom};
  }
  return {};
}

void draw_triangle_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                         ArrowDirection direction, const gfx::Color& color,
                         gfx::Size size) {
  if (const gfx::Rect box = box_in(rect, size); has_area(box)) {
    canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
  }
}

void draw_smooth_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                       ArrowDirection direction, const gfx::Color& color,
                       float depth) {
  if (!has_area(rect)) {
    return;
  }
  const bool upright = is_upright(direction);
  const bool level = is_level(direction);
  const float high = std::min({depth, upright ? rect.width() / 2 : rect.width(),
                               level ? rect.height() / 2 : rect.height()});
  if (!(high >= 1) || !std::isfinite(high)) {
    return;
  }
  const gfx::Rect box =
      box_in(rect, {upright ? 2 * high : high, level ? 2 * high : high}, false);
  canvas.fill_convex_polygon(arrow_points(box, direction), {.color = color});
}

void draw_rounded_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                        ArrowDirection direction, const gfx::Color& color,
                        const RoundedArrow& arrow) {
  const gfx::Rect box = square_in(rect, 2 * arrow.half);
  if (!has_area(box)) {
    return;
  }
  const float rounding = std::min(arrow.rounding, box.width() / 4);
  const float wide = (box.width() - rounding) / 2;
  const std::array<gfx::Point, 3> points =
      arrow_angle(box, direction, wide, wide * arrow.height);
  canvas.fill_convex_polygon(points, {.color = color});
  canvas.stroke_polyline(points, true,
                         {.color = color,
                          .stroke_width = rounding,
                          .join = gfx::Paint::Join::round});
}

void draw_stepped_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                        ArrowDirection direction, const gfx::Color& color,
                        float side) {
  if (!has_area(rect)) {
    return;
  }
  if (is_diagonal(direction)) {
    draw_triangle_arrow(canvas, rect, direction, color, {side, side});
    return;
  }
  const bool upright = is_upright(direction);
  const float room = std::min(side, upright ? rect.width() : rect.height()) - 1;
  constexpr float longest = 255;
  const int half =
      static_cast<int>(std::floor(std::clamp(room, 0.0F, longest) / 2));
  const float base = static_cast<float>(2 * half) + 1;
  const float depth = static_cast<float>(half) + 1;
  const gfx::Rect box =
      box_in(rect, upright ? gfx::Size{base, depth} : gfx::Size{depth, base});
  for (int i = 0; i <= half; i++) {
    const auto inset = static_cast<float>(i);
    const float along = has_tip_first(direction) ? depth - inset - 1 : inset;
    fill(canvas,
         upright ? gfx::Rect{box.x0 + inset, box.y0 + along, box.x1 - inset,
                             box.y0 + along + 1}
                 : gfx::Rect{box.x0 + along, box.y0 + inset, box.x0 + along + 1,
                             box.y1 - inset},
         color);
  }
}

void draw_tipped_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                       ArrowDirection direction, const gfx::Color& color,
                       float depth, float tip) {
  constexpr float deepest = 64;
  if (!has_area(rect)) {
    return;
  }
  const bool upright = is_upright(direction);
  const bool level = is_level(direction);
  const auto deep_enough = [tip](float base) {
    return std::floor((base - tip) / 2) + 1;
  };
  const float fit = std::min(
      {depth, deepest,
       upright ? deep_enough(rect.width()) : std::floor(rect.width()),
       level ? deep_enough(rect.height()) : std::floor(rect.height())});
  if (!(fit >= 1)) {
    return;
  }
  const float base = (2 * fit) - 2 + tip;
  const gfx::Rect box =
      box_in(rect, {upright ? base : fit, level ? base : fit});
  for (std::int32_t i = 0; i < static_cast<std::int32_t>(fit); i++) {
    fill(canvas, tipped_line(box, direction, fit, static_cast<float>(i), tip),
         color);
  }
}

void draw_scaled_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                       ArrowDirection direction, const gfx::Color& color,
                       float scale, int rows) {
  if (!has_area(rect)) {
    return;
  }
  if (is_diagonal(direction)) {
    constexpr float corner = 6;
    const float side = std::round(corner * scale);
    draw_triangle_arrow(canvas, rect, direction, color, {side, side});
    return;
  }
  const bool upright = is_upright(direction);
  const auto count = static_cast<float>(rows);
  const float across = (2 * count) - 1;
  const float wide = std::round(across * scale);
  const float deep = std::round(count * scale);
  const gfx::Rect box =
      box_in(rect, upright ? gfx::Size{wide, deep} : gfx::Size{deep, wide});
  // each row begins and ends on a whole pixel, so that none gets lost
  const float x_step = box.width() / (upright ? across : count);
  const float y_step = box.height() / (upright ? count : across);
  for (int row = 0; row < rows; row++) {
    const auto depth = static_cast<float>(row);
    const auto from =
        static_cast<float>(has_tip_first(direction) ? rows - 1 - row : row);
    const gfx::Rect cells =
        upright ? gfx::Rect{from, depth, across - from, depth + 1}
                : gfx::Rect{depth, from, depth + 1, across - from};
    fill(canvas,
         {box.x0 + std::round(cells.x0 * x_step),
          box.y0 + std::round(cells.y0 * y_step),
          box.x0 + std::round(cells.x1 * x_step),
          box.y0 + std::round(cells.y1 * y_step)},
         color);
  }
}

std::span<const std::string_view> ArrowRows::toward(
    ArrowDirection direction) const {
  switch (direction) {
    case ArrowDirection::left:
      return left;
    case ArrowDirection::right:
      return right;
    case ArrowDirection::up:
      return up;
    default:
      return down;
  }
}

void draw_pattern_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                        ArrowDirection direction, const gfx::Color& color,
                        float scale, const ArrowRows& rows, float corner) {
  if (!has_area(rect)) {
    return;
  }
  if (is_diagonal(direction)) {
    const float side = std::round(corner * scale);
    draw_triangle_arrow(canvas, rect, direction, color, {side, side});
    return;
  }
  const std::span<const std::string_view> pattern = rows.toward(direction);
  draw_pattern(canvas, pattern_in(rect, pattern, scale), pattern, '#', color);
}

}  // namespace lookcommon
