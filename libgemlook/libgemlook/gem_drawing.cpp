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
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace gemlook::details {

using ngui::look::ColorRole;

namespace {

// The size of a font whose lines are about as high as those of GEM's own:
// 16 pixels.
constexpr float theme_font_size = 12;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

Inks inks_of(const Palette& palette) {
  const gfx::Color paper = palette.get(ColorRole::panel_background);
  return inks_from(paper, over(palette.get(ColorRole::panel_text), paper));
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
