// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenlooklook/private/open_look_drawing.hpp>

#include <libopenlooklook/private/open_look_colors.hpp>
#include <libopenlooklook/private/open_look_control_look.hpp>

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
#include <numbers>

namespace openlooklook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The font size at which OPEN LOOK was measured.
constexpr float theme_font_size = 12;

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

void draw_capsule(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const Shades& shades, Edge edge, const gfx::Color& color,
                  BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  const float radius = std::min(rect.width(), rect.height()) / 2;
  const auto radii_of = [&](float size) {
    const auto corner = [&](Border one, Border other) {
      return borders.has(one) && borders.has(other) ? std::max(0.0F, size)
                                                    : 0.0F;
    };
    return gfx::Radii{.tl = corner(Border::left, Border::top),
                      .tr = corner(Border::right, Border::top),
                      .br = corner(Border::right, Border::bottom),
                      .bl = corner(Border::left, Border::bottom)};
  };
  // The colors change where the light would graze the round ends: at the lower
  // left and at the upper right. The gradient runs across the line between
  // these two points and has no width.
  const float graze = radius * (1 - std::numbers::sqrt2_v<float> / 2);
  const gfx::Point from{rect.x0 + graze, rect.y1 - graze};
  const gfx::Point to{rect.x1 - graze, rect.y0 + graze};
  const gfx::Point middle{(from.x + to.x) / 2, (from.y + to.y) / 2};
  const gfx::Point across{from.y - to.y, to.x - from.x};
  const bool raised = edge == Edge::raised;
  const gfx::Color first = raised ? shades.light : shades.dark;
  const gfx::Color second = raised ? shades.dark : shades.light;
  canvas.fill_rrect({.rect = rect, .radii = radii_of(radius)},
                    {.gradient = gfx::LinearGradient{
                         .p0 = {middle.x - across.x, middle.y - across.y},
                         .p1 = {middle.x + across.x, middle.y + across.y},
                         .stops = {{{.offset = 0, .color = first},
                                    {.offset = 0.5F, .color = first},
                                    {.offset = 0.5F, .color = second},
                                    {.offset = 1, .color = second}}},
                         .count = 4}});
  if (const gfx::Rect inside = inset_sides(rect, line_width, borders);
      has_area(inside)) {
    canvas.fill_rrect({.rect = inside, .radii = radii_of(radius - line_width)},
                      {.color = color});
  }
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Shades& shades,
              bool pressed) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Color upper = pressed ? shades.dark : shades.light;
  const gfx::Color lower = pressed ? shades.light : shades.dark;
  const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  fill(canvas, inside, pressed ? shades.groove : shades.surface);
  fill(canvas, {inside.x0, rect.y0, inside.x1, inside.y0}, upper);
  fill(canvas, {rect.x0, inside.y0, inside.x0, inside.y1}, upper);
  fill(canvas, {inside.x0, inside.y1, inside.x1, rect.y1}, lower);
  fill(canvas, {inside.x1, inside.y0, rect.x1, inside.y1}, lower);
}

void draw_etched(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                 BorderFlags borders) {
  draw_edge(canvas, rect, shades, Edge::sunken, borders);
  draw_edge(canvas, rect, shades, Edge::raised, borders);
}

void draw_focus(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags) {
  // half as high as in OPEN LOOK, where it stands half below the control: a
  // view cannot draw there
  constexpr float depth = 5;
  constexpr float base = (2 * depth) - 1;
  if (!shows_focus(flags) || !has_area(rect)) {
    return;
  }
  const gfx::Rect foot{rect.x0, std::max(rect.y0, rect.y1 - depth), rect.x1,
                       rect.y1};
  // the surface shows around it, so that it stands out from an edge
  const gfx::Rect room = box_in(foot, {base + edge_width, depth});
  fill(context.canvas, room, context.palette.get(ColorRole::panel_background));
  draw_arrow(context.canvas, room, ArrowDirection::up,
             context.palette.get(ColorRole::keyboard_navigation), depth);
}

void draw_carved_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                       ArrowDirection direction, const Shades& shades,
                       float half) {
  constexpr float largest = 32;
  if (!has_area(rect) || !(half >= 1)) {
    return;
  }
  // as high as it is wide: every other line is narrower by two pixels
  const float fit =
      std::min({half, largest,
                std::floor((std::min(rect.width(), rect.height()) - 1) / 2)});
  const float size = (2 * fit) + 1;
  const gfx::Rect box = box_in(rect, {size, size});
  if (!(fit >= 1) || !has_area(box)) {
    return;
  }
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  // whether the base comes first, from above or from the left
  const bool onward =
      direction == ArrowDirection::down || direction == ArrowDirection::right;
  // the pixels \a from to \a to of line \a i, counted from the base
  const auto draw = [&](float i, float from, float to,
                        const gfx::Color& color) {
    const float line = onward ? i : size - 1 - i;
    fill(canvas,
         upright ? gfx::Rect{box.x0 + from, box.y0 + line, box.x0 + to,
                             box.y0 + line + 1}
                 : gfx::Rect{box.x0 + line, box.y0 + from, box.x0 + line + 1,
                             box.y0 + to},
         color);
  };
  // the edges that look up or to the left are in the shade, as it is carved
  const gfx::Color base = onward ? shades.dark : shades.light;
  const gfx::Color tip = onward ? shades.light : shades.dark;
  const auto lines = static_cast<std::int32_t>(size);
  for (std::int32_t i = 0; i < lines; i++) {
    const auto line = static_cast<float>(i);
    const float less = std::floor(line / 2);
    const float from = less;
    const float to = size - less;
    if (i == 0) {
      draw(line, from, to, base);
    } else if (i == lines - 1) {
      draw(line, from, to, tip);
    } else {
      draw(line, from + 1, to - 1, shades.carving);
      draw(line, from, from + 1, shades.dark);
      draw(line, to - 1, to, shades.light);
    }
  }
}

void draw_filling(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color, const gfx::Color& shine,
                  layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  constexpr float rounding = 2;
  constexpr float shine_start = 3;
  const float radius =
      std::min(rounding, std::min(rect.width(), rect.height()) / 2);
  canvas.fill_rrect({.rect = rect, .radii = gfx::Radii::uniform(radius)},
                    {.color = color});
  // the second line of pixels
  if (orientation == layout::Orientation::horizontal) {
    fill(canvas,
         {rect.x0 + shine_start, rect.y0 + line_width, rect.x1 - line_width,
          std::min(rect.y0 + edge_width, rect.y1)},
         shine);
  } else {
    fill(canvas,
         {rect.x0 + line_width, rect.y0 + line_width,
          std::min(rect.x0 + edge_width, rect.x1), rect.y1 - shine_start},
         shine);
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
  // the short stroke down and the long one up, which ends beside the box
  constexpr float theme_box = 13;
  constexpr auto short_stroke = std::to_array<gfx::Point>(
      {{0.3F, 6}, {2.8F, 4.6F}, {6, 7.6F}, {6.6F, 10.8F}});
  constexpr auto long_stroke = std::to_array<gfx::Point>(
      {{4.8F, 7.6F}, {13.4F, -2}, {14.8F, -2}, {6.6F, 10.8F}});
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

}  // namespace openlooklook::details
