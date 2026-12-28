// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgemlook/private/gem_drawing.hpp>

#include <libgemlook/private/gem_colors.hpp>
#include <libgemlook/private/gem_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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

namespace gemlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The size of a font whose lines are about as high as those of GEM's own:
// 16 pixels.
constexpr float theme_font_size = 12;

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

Inks inks_of(const Palette& palette) {
  const gfx::Color paper = palette.get(ColorRole::panel_background);
  return inks_from(paper, over(palette.get(ColorRole::panel_text), paper));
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

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, {.color = color});
  }
}

void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& line,
              const gfx::Color& inside, float thickness, BorderFlags borders) {
  fill(canvas, rect, inside);
  draw_lines(canvas, rect, line, borders, thickness);
}

void draw_shadow(gfx::Canvas& canvas, const gfx::Rect& box,
                 const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  // it begins a pixel from the corner
  fill(canvas,
       {box.x1, box.y0 + line_width, box.x1 + shadow_width,
        box.y1 + shadow_width},
       color);
  fill(canvas, {box.x0 + line_width, box.y1, box.x1, box.y1 + shadow_width},
       color);
}

void draw_round(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& line, const gfx::Color& inside) {
  const auto draw = [&canvas](const gfx::Rect& area, const gfx::Color& color) {
    if (has_area(area)) {
      const float radius = std::min(area.width(), area.height()) / 2;
      canvas.fill_rrect({.rect = area, .radii = gfx::Radii::uniform(radius)},
                        {.color = color});
    }
  };
  draw(rect, line);
  draw(rect.inset_by_copy(line_width, line_width), inside);
}

void draw_pattern(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& paper, const gfx::Color& dots) {
  fill(canvas, rect, paper);
  // no screen is as high as this
  constexpr float highest = 16384;
  if (!has_area(rect) || rect.height() > highest) {
    return;
  }
  const auto rows = static_cast<std::int32_t>(std::ceil(rect.height() / 2));
  for (std::int32_t row = 0; row < rows; row++) {
    const float y = rect.y0 + (2 * static_cast<float>(row));
    fill(canvas, {rect.x0, y, rect.x1, std::min(y + 1, rect.y1)}, dots);
  }
}

void draw_focus(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags, const gfx::Color& color) {
  gfx::Rect line = rect.inset_by_copy(line_width, line_width);
  if (shows_focus(flags) && has_area(line)) {
    draw_lines(context.canvas, line, color);
  }
}

void draw_outline_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                        ArrowDirection direction, const gfx::Color& color) {
  // It points up in a box of 8 x 10: the strokes of its head, the ends of
  // these, what goes back to the shaft, and the shaft.
  constexpr float across = 8;
  constexpr float along = 10;
  constexpr auto lines = std::to_array<gfx::Rect>({{3, 0, 5, 1},
                                                   {2, 1, 6, 2},
                                                   {1, 2, 3, 3},
                                                   {5, 2, 7, 3},
                                                   {0, 3, 2, 4},
                                                   {6, 3, 8, 4},
                                                   {0, 4, 1, 5},
                                                   {7, 4, 8, 5},
                                                   {0, 5, 3, 6},
                                                   {5, 5, 8, 6},
                                                   {2, 6, 3, 9},
                                                   {5, 6, 6, 9},
                                                   {2, 9, 6, 10}});
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const bool turned =
      direction == ArrowDirection::down || direction == ArrowDirection::right;
  const gfx::Size size =
      upright ? gfx::Size{across, along} : gfx::Size{along, across};
  if (!has_area(rect) || rect.width() < size.w || rect.height() < size.h) {
    return;
  }
  const gfx::Rect box = box_in(rect, size);
  for (const gfx::Rect& line : lines) {
    const float from = turned ? along - line.y1 : line.y0;
    const float to = turned ? along - line.y0 : line.y1;
    fill(canvas,
         upright ? gfx::Rect{box.x0 + line.x0, box.y0 + from, box.x0 + line.x1,
                             box.y0 + to}
                 : gfx::Rect{box.x0 + from, box.y0 + line.x0, box.x0 + to,
                             box.y0 + line.x1},
         color);
  }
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
  // the short stroke down and the long one up, in a box of 18
  constexpr float theme_box = 18;
  constexpr auto short_stroke =
      std::to_array<gfx::Point>({{3, 9}, {5, 8}, {8, 15}, {6, 15}});
  constexpr auto long_stroke =
      std::to_array<gfx::Point>({{6, 15}, {13, 3}, {15, 3}, {8, 15}});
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

}  // namespace gemlook::details
