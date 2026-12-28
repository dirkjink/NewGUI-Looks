// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libworkbenchlook/private/workbench_drawing.hpp>

#include <libworkbenchlook/private/workbench_colors.hpp>
#include <libworkbenchlook/private/workbench_control_look.hpp>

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
#include <cstdint>

namespace workbenchlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The size of a font whose capitals are as high as those of topaz, the font of
// Workbench: 7 pixels.
constexpr float theme_font_size = 10;

// The colors of an edge's lines: above and at the left, below and at the right.
struct Lines {
  gfx::Color upper{};
  gfx::Color lower{};
};

// The left line goes down to the corner, the right one up to it.
void draw_line_pair(gfx::Canvas& canvas, gfx::Rect& rect, const Lines& lines,
                    BorderFlags borders) {
  const float left = borders.has(Border::left) ? line_width : 0;
  const float top = borders.has(Border::top) ? line_width : 0;
  const float right = borders.has(Border::right) ? line_width : 0;
  const float bottom = borders.has(Border::bottom) ? line_width : 0;
  fill(canvas, {rect.x0, rect.y0, rect.x1 - right, rect.y0 + top}, lines.upper);
  fill(canvas, {rect.x0, rect.y0 + top, rect.x0 + left, rect.y1}, lines.upper);
  fill(canvas, {rect.x0 + left, rect.y1 - bottom, rect.x1, rect.y1},
       lines.lower);
  fill(canvas, {rect.x1 - right, rect.y0, rect.x1, rect.y1 - bottom},
       lines.lower);
  rect = inset_sides(rect, line_width, borders);
}

// Line \a i, from the tip on, of an arrow \a depth high whose tip is \a tip
// wide and that fills \a box. In a corner its two sides are the arrow's; there
// the lines go away from it.
gfx::Rect arrow_line(const gfx::Rect& box, ArrowDirection direction,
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

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
}

Shades panel_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::panel_background));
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

gfx::Rect box_in(const gfx::Rect& rect, gfx::Size size) {
  const float width = std::min(size.w, rect.width());
  const float height = std::min(size.h, rect.height());
  const float x = rect.x0 + std::floor((rect.width() - width) / 2);
  const float y = rect.y0 + std::floor((rect.height() - height) / 2);
  return {x, y, x + width, y + height};
}

gfx::Rect inset_sides(const gfx::Rect& rect, float by, BorderFlags borders) {
  return {rect.x0 + (borders.has(Border::left) ? by : 0),
          rect.y0 + (borders.has(Border::top) ? by : 0),
          rect.x1 - (borders.has(Border::right) ? by : 0),
          rect.y1 - (borders.has(Border::bottom) ? by : 0)};
}

void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders) {
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (has_area(rect)) {
    const gfx::Paint paint{.color = color};
    // the horizontal lines from side to side, the vertical ones between
    // them, so that no pixel is drawn twice
    if (borders.has(Border::top)) {
      canvas.fill_rect({rect.x0, rect.y0, rect.x1, rect.y0 + line_width},
                       paint);
    }
    if (borders.has(Border::bottom)) {
      canvas.fill_rect({rect.x0, rect.y1 - line_width, rect.x1, rect.y1},
                       paint);
    }
    if (borders.has(Border::left) && inner.y0 < inner.y1) {
      canvas.fill_rect({rect.x0, inner.y0, rect.x0 + line_width, inner.y1},
                       paint);
    }
    if (borders.has(Border::right) && inner.y0 < inner.y1) {
      canvas.fill_rect({rect.x1 - line_width, inner.y0, rect.x1, inner.y1},
                       paint);
    }
  }
  rect = inner;
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, {.color = color});
  }
}

void draw_edge(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
               Edge edge, BorderFlags borders) {
  const bool raised = edge == Edge::raised;
  draw_line_pair(canvas, rect,
                 {.upper = raised ? shades.light : shades.dark,
                  .lower = raised ? shades.dark : shades.light},
                 borders);
}

void draw_surface(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                  Edge edge, const gfx::Color& color, BorderFlags borders) {
  fill(canvas, rect, color);
  draw_edge(canvas, rect, shades, edge, borders);
}

void draw_round(gfx::Canvas& canvas, const gfx::Rect& rect,
                const Shades& shades, Edge edge, const gfx::Color& color) {
  if (!has_area(rect)) {
    return;
  }
  constexpr float roundness = 0.27F;
  const float radius =
      std::round(std::min(rect.width(), rect.height()) * roundness);
  // The light comes from the upper left: the color of the edge turns in the
  // other two corners.
  const bool raised = edge == Edge::raised;
  const gfx::Color upper = raised ? shades.light : shades.dark;
  const gfx::Color lower = raised ? shades.dark : shades.light;
  constexpr float half = 0.5F;
  const gfx::Point middle{(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
  const gfx::Point across{rect.height() / 2, rect.width() / 2};
  canvas.fill_rrect(
      {.rect = rect, .radii = gfx::Radii::uniform(radius)},
      {.gradient = gfx::LinearGradient{
           // from corner to corner, at right angles to the other diagonal
           .p0 = middle - across,
           .p1 = middle + across,
           .stops = {{{.offset = 0, .color = upper},
                      {.offset = half, .color = upper},
                      {.offset = half, .color = lower},
                      {.offset = 1, .color = lower}}},
           .count = 4}});
  if (const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
      has_area(inside)) {
    canvas.fill_rrect(
        {.rect = inside,
         .radii = gfx::Radii::uniform(std::max(0.0F, radius - line_width))},
        {.color = color});
  }
}

void draw_ridge(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                BorderFlags borders) {
  draw_edge(canvas, rect, shades, Edge::raised, borders);
  draw_edge(canvas, rect, shades, Edge::sunken, borders);
}

void draw_focus(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags) {
  gfx::Rect line = rect.inset_by_copy(line_width, line_width);
  if (!shows_focus(flags) || !has_area(line)) {
    return;
  }
  draw_lines(context.canvas, line,
             context.palette.get(ColorRole::keyboard_navigation));
}

void draw_chevron(gfx::Canvas& canvas, const gfx::Rect& rect,
                  ArrowDirection direction, const gfx::Color& color,
                  float depth) {
  constexpr float deepest = 64;
  constexpr float stroke = 2;
  if (!has_area(rect)) {
    return;
  }
  // every row is wider by a pixel at each side; the tip is a stroke wide
  const float fit = std::min(
      {depth, deepest, std::floor(std::min(rect.width(), rect.height()) / 2)});
  if (!(fit >= 1)) {
    return;
  }
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const bool tip_first =
      direction == ArrowDirection::up || direction == ArrowDirection::left;
  const float base = 2 * fit;
  const gfx::Rect box =
      box_in(rect, upright ? gfx::Size{base, fit} : gfx::Size{fit, base});
  for (std::int32_t i = 0; i < static_cast<std::int32_t>(fit); i++) {
    const auto row = static_cast<float>(i);
    const float along = tip_first ? row : fit - 1 - row;
    for (const float from : {fit - 1 - row, fit - 1 + row}) {
      fill(canvas,
           upright ? gfx::Rect{box.x0 + from, box.y0 + along,
                               box.x0 + from + stroke, box.y0 + along + 1}
                   : gfx::Rect{box.x0 + along, box.y0 + from,
                               box.x0 + along + 1, box.y0 + from + stroke},
           color);
    }
  }
}

void draw_trough(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                 const gfx::Color& color) {
  draw_surface(canvas, rect, shades, Edge::raised, shades.surface);
  rect = rect.inset_by_copy(line_width, line_width);
  fill(canvas, rect, color);
}

void draw_thumb(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& color) {
  fill(canvas, rect, color);
  fill(canvas, {rect.x0, rect.y1 - line_width, rect.x1, rect.y1}, hex(0));
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float depth,
                float tip) {
  constexpr float deepest = 64;
  if (!has_area(rect)) {
    return;
  }
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const bool across =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  // where there is less room it is smaller
  const auto deep_enough = [tip](float base) {
    return std::floor((base - tip) / 2) + 1;
  };
  const float fit = std::min(
      {depth, deepest,
       upright ? deep_enough(rect.width()) : std::floor(rect.width()),
       across ? deep_enough(rect.height()) : std::floor(rect.height())});
  if (!(fit >= 1)) {
    return;
  }
  const float base = (2 * fit) - 2 + tip;
  const gfx::Rect box =
      box_in(rect, {upright ? base : fit, across ? base : fit});
  // one line of pixels after the other
  for (std::int32_t i = 0; i < static_cast<std::int32_t>(fit); i++) {
    fill(canvas, arrow_line(box, direction, fit, static_cast<float>(i), tip),
         color);
  }
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  // the short stroke down and the long one up, in a box of 20
  constexpr float theme_box = 20;
  constexpr auto short_stroke =
      std::to_array<gfx::Point>({{5, 8}, {7, 8}, {7, 15}, {5, 15}});
  constexpr auto long_stroke =
      std::to_array<gfx::Point>({{5, 15}, {12, 5}, {14, 5}, {8, 15}});
  if (!has_area(box)) {
    return;
  }
  const float unit = std::min(box.width(), box.height()) / theme_box;
  const auto draw = [&](auto points) {
    for (gfx::Point& point : points) {
      point = {box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
    }
    canvas.fill_convex_polygon(points, {.color = color});
  };
  draw(short_stroke);
  draw(long_stroke);
}

}  // namespace workbenchlook::details
