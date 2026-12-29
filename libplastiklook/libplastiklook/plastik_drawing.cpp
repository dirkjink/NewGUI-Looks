// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplastiklook/private/plastik_drawing.hpp>

#include <libplastiklook/private/plastik_colors.hpp>
#include <libplastiklook/private/plastik_control_look.hpp>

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

namespace plastiklook::details {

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
  return {.panel = panel,
          .text = get(ColorRole::panel_text),
          .base = get(ColorRole::document_background),
          .button = get(ColorRole::control_background),
          .line = get(ColorRole::control_border),
          .accent = get(ColorRole::menu_selected_background),
          .focus = get(ColorRole::keyboard_navigation)};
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

void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& line,
              const gfx::Paint& inside, BorderFlags borders, float radius) {
  fill_round(canvas, rect, radii_of(borders, radius), {.color = line});
  rect = inset_sides(rect, line_width, borders);
  fill_round(canvas, rect,
             radii_of(borders, std::max(0.0F, radius - line_width)), inside);
}

void draw_bevel(gfx::Canvas& canvas, const gfx::Rect& rect, const Bevel& bevel,
                BorderFlags borders, Border side, float radius) {
  if (!has_area(rect)) {
    return;
  }
  const bool level = side == Border::left;
  const Border side_start = level ? Border::left : Border::top;
  const Border side_end = level ? Border::right : Border::bottom;
  const Border side_near = level ? Border::top : Border::left;
  const Border side_far = level ? Border::bottom : Border::right;
  // the gradient, brighter or darker by \a factor
  const auto paint = [&](float factor) {
    return gfx::Paint{
        .gradient = gfx::LinearGradient{
            .p0 = {rect.x0, rect.y0},
            .p1 = level ? gfx::Point{rect.x1, rect.y0}
                        : gfx::Point{rect.x0, rect.y1},
            .stops = {{{.offset = 0, .color = times(bevel.start, factor)},
                       {.offset = 1, .color = times(bevel.end, factor)}}},
            .count = 2}};
  };
  fill_round(canvas, rect, radii_of(borders, radius), paint(1));
  // the corners stay round
  const gfx::Rect between =
      inset_sides(rect, line_width, BorderFlags(side_start) | side_end);
  const auto strip = [](const gfx::Rect& of, Border at) {
    gfx::Rect part = of;
    switch (at) {
      case Border::top:
        part.y1 = std::min(of.y0 + line_width, of.y1);
        break;
      case Border::bottom:
        part.y0 = std::max(of.y1 - line_width, of.y0);
        break;
      case Border::left:
        part.x1 = std::min(of.x0 + line_width, of.x1);
        break;
      case Border::right:
        part.x0 = std::max(of.x1 - line_width, of.x0);
        break;
    }
    return part;
  };
  if (borders.has(side_near)) {
    fill(canvas, strip(between, side_near), paint(bevel.near));
  }
  if (borders.has(side_far)) {
    fill(canvas, strip(between, side_far), paint(bevel.far));
  }
  const gfx::Rect across =
      inset_sides(rect, line_width, BorderFlags(side_near) | side_far);
  if (borders.has(side_start)) {
    fill(canvas, strip(across, side_start), bevel.light);
  }
  if (borders.has(side_end)) {
    fill(canvas, strip(across, side_end), bevel.shade);
  }
}

void draw_surface(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& line,
                  const Bevel& bevel, BorderFlags borders, Border side,
                  float radius) {
  fill_round(canvas, rect, radii_of(borders, radius), {.color = line});
  rect = inset_sides(rect, line_width, borders);
  draw_bevel(canvas, rect, bevel, borders, side,
             std::max(0.0F, radius - line_width));
}

void draw_glow(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
               BorderFlags borders) {
  constexpr float part = 0.41F;
  gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  draw_lines(canvas, inside, theme.accent.with_alpha(part), borders);
}

void draw_inner_lines(gfx::Canvas& canvas, gfx::Rect& rect,
                      const gfx::Color& above, const gfx::Color& below,
                      BorderFlags borders) {
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (has_area(rect) && has_area(inner)) {
    const auto side = [&](Border at, const gfx::Rect& part,
                          const gfx::Color& color) {
      if (borders.has(at)) {
        fill(canvas, part, color);
      }
    };
    side(Border::top, {inner.x0, rect.y0, inner.x1, inner.y0}, above);
    side(Border::left, {rect.x0, inner.y0, inner.x0, inner.y1}, above);
    side(Border::bottom, {inner.x0, inner.y1, inner.x1, rect.y1}, below);
    side(Border::right, {inner.x1, inner.y0, rect.x1, inner.y1}, below);
  }
  rect = inner;
}

void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color) {
  // a view's size is not bounded, a screen's is
  constexpr float longest = 8192;
  constexpr float period = 2 * line_width;
  if (!has_area(rect) || rect.width() < period || rect.height() < period) {
    return;
  }
  const auto dots = [&](float length) {
    return static_cast<std::int32_t>(
        std::ceil(std::floor(std::min(length, longest)) / period));
  };
  const std::int32_t across = dots(rect.width());
  const std::int32_t down = dots(rect.height() - line_width);
  const auto dot = [&](float x, float y) {
    fill(canvas, {x, y, x + line_width, y + line_width}, color);
  };
  for (std::int32_t i = 0; i < across; i++) {
    const float x = rect.x0 + (static_cast<float>(i) * period);
    dot(x, rect.y0);
    dot(x, rect.y1 - line_width);
  }
  // the first ones are those of the line above
  for (std::int32_t i = 1; i < down; i++) {
    const float y = rect.y0 + (static_cast<float>(i) * period);
    dot(rect.x0, y);
    dot(rect.x1 - line_width, y);
  }
}

void draw_dot(gfx::Canvas& canvas, const gfx::Point& at,
              const gfx::Color& color) {
  constexpr float darker = 0.83F;
  constexpr float size = 2;
  fill(canvas, {at.x, at.y, at.x + size, at.y + size}, times(color, darker));
  fill(canvas, {at.x + 1, at.y + 1, at.x + size, at.y + size}, lit(color));
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                float depth) {
  if (!has_area(rect)) {
    return;
  }
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const bool across =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  // where there is less room it is smaller
  const float high = std::min({depth, upright ? rect.width() / 2 : rect.width(),
                               across ? rect.height() / 2 : rect.height()});
  if (!(high >= 1) || !std::isfinite(high)) {
    return;
  }
  const gfx::Rect box = box_in(
      rect, {upright ? 2 * high : high, across ? 2 * high : high}, false);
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
  // two strokes from corner to corner, 9 units long and wide
  constexpr auto stroke = std::to_array<gfx::Point>(
      {{3, 2}, {4, 2}, {11, 9}, {11, 10}, {10, 11}, {9, 11}, {2, 4}, {2, 3}});
  if (!(unit > 0) || !std::isfinite(unit)) {
    return;
  }
  for (const bool mirrored : {false, true}) {
    auto points = stroke;
    for (gfx::Point& point : points) {
      const float x = mirrored ? check_box_size - point.x : point.x;
      point = {origin.x + (x * unit), origin.y + (point.y * unit)};
    }
    canvas.fill_convex_polygon(points, {.color = color});
  }
}

}  // namespace plastiklook::details
