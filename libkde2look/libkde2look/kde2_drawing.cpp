// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde2look/private/kde2_drawing.hpp>

#include <libkde2look/private/kde2_colors.hpp>
#include <libkde2look/private/kde2_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/line.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace kde2look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The font size the lengths of the look are for.
constexpr float base_font_size = 12;

using Triangle = std::array<gfx::Point, 3>;

// A triangle in \a box: its tip, then the ends of its base, against the sense
// of the clock for an arrow up.
Triangle triangle_in(const gfx::Rect& box, ArrowDirection direction) {
  const float x = (box.x0 + box.x1) / 2;
  const float y = (box.y0 + box.y1) / 2;
  const gfx::Point left_top{box.x0, box.y0};
  const gfx::Point right_top{box.x1, box.y0};
  const gfx::Point right_bottom{box.x1, box.y1};
  const gfx::Point left_bottom{box.x0, box.y1};
  switch (direction) {
    case ArrowDirection::left:
      return {{{box.x0, y}, right_bottom, right_top}};
    case ArrowDirection::right:
      return {{{box.x1, y}, left_top, left_bottom}};
    case ArrowDirection::up:
      return {{{x, box.y0}, left_bottom, right_bottom}};
    case ArrowDirection::down:
      return {{{x, box.y1}, right_top, left_top}};
    case ArrowDirection::left_up:
      return {{left_top, left_bottom, right_top}};
    case ArrowDirection::right_up:
      return {{right_top, left_top, right_bottom}};
    case ArrowDirection::right_down:
      return {{right_bottom, right_top, left_bottom}};
    case ArrowDirection::left_down:
      return {{left_bottom, right_bottom, left_top}};
  }
  return {{{x, box.y0}, left_bottom, right_bottom}};
}

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    base_font_size);
}

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
}

float line_height(const text::TextSystem& text) {
  const text::FontHeight height = text.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading);
}

Theme theme_of(const Palette& palette) {
  return make_theme(palette.get(ColorRole::panel_background),
                    palette.get(ColorRole::list_selected_background));
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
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

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, {.color = color});
  }
}

void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders, float width) {
  const gfx::Rect inner = inset_sides(rect, width, borders);
  if (has_area(rect)) {
    const float across = std::min(width, rect.width());
    const float down = std::min(width, rect.height());
    // the horizontal lines from side to side, the vertical ones between them
    if (borders.has(Border::top)) {
      fill(canvas, {rect.x0, rect.y0, rect.x1, rect.y0 + down}, color);
    }
    if (borders.has(Border::bottom)) {
      fill(canvas, {rect.x0, rect.y1 - down, rect.x1, rect.y1}, color);
    }
    if (borders.has(Border::left)) {
      fill(canvas, {rect.x0, inner.y0, rect.x0 + across, inner.y1}, color);
    }
    if (borders.has(Border::right)) {
      fill(canvas, {rect.x1 - across, inner.y0, rect.x1, inner.y1}, color);
    }
  }
  rect = inner;
}

void draw_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& upper, const gfx::Color& lower,
               BorderFlags borders) {
  if (has_area(rect)) {
    gfx::Rect line = rect;
    draw_lines(canvas, line, lower, borders & ~upper_sides);
    line = rect;
    if (borders.has(Border::right)) {
      line.x1 -= line_width;
    }
    if (borders.has(Border::bottom)) {
      line.y1 -= line_width;
    }
    draw_lines(canvas, line, upper, borders & upper_sides);
  }
}

float gradient_length(float room) {
  if (room <= short_gradient) {
    return short_gradient;
  }
  return room <= middle_gradient ? middle_gradient : long_gradient;
}

void fill_gradient(gfx::Canvas& canvas, const gfx::Rect& rect,
                   const Theme& theme, float length, float first,
                   layout::Orientation orientation) {
  if (!has_area(rect) || !(length > 0)) {
    return;
  }
  // the colors are those of the middle of each pixel
  constexpr float half = 0.5F;
  const bool down = orientation == layout::Orientation::vertical;
  const gfx::Point start = down ? gfx::Point{rect.x0, rect.y0 - first + half}
                                : gfx::Point{rect.x0 - first + half, rect.y0};
  const gfx::Point end = down ? gfx::Point{start.x, start.y + length}
                              : gfx::Point{start.x + length, start.y};
  canvas.fill_rect(rect, {.gradient = gfx::LinearGradient{
                              .p0 = start,
                              .p1 = end,
                              .stops = {{{.offset = 0, .color = theme.midlight},
                                         {.offset = 1, .color = theme.low}}},
                              .count = 2}});
}

void draw_outline(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (borders.has(Border::top)) {
    fill(canvas, {inner.x0, rect.y0, inner.x1, rect.y0 + line_width}, color);
  }
  if (borders.has(Border::bottom)) {
    fill(canvas, {inner.x0, rect.y1 - line_width, inner.x1, rect.y1}, color);
  }
  if (borders.has(Border::left)) {
    fill(canvas, {rect.x0, inner.y0, rect.x0 + line_width, inner.y1}, color);
  }
  if (borders.has(Border::right)) {
    fill(canvas, {rect.x1 - line_width, inner.y0, rect.x1, inner.y1}, color);
  }
}

void draw_raised_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const Theme& theme, bool held, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (held) {
    draw_edge(canvas, rect, line_color, theme.light, borders);
    draw_edge(canvas, inner, theme.edge, theme.midlight, borders);
    return;
  }
  draw_edge(canvas, rect, theme.light, line_color, borders);
  draw_edge(canvas, inner, theme.midlight, theme.edge, borders);
}

void draw_full_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                    const gfx::Color& upper, const gfx::Color& lower,
                    BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect edge = rect;
  draw_lines(canvas, edge, lower, borders & lower_sides);
  edge = rect;
  draw_lines(canvas, edge, upper, borders & upper_sides);
}

void draw_sunk_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                    const Theme& theme, const gfx::Color& inner,
                    BorderFlags borders) {
  draw_full_edge(canvas, rect, theme.mid, theme.light, borders);
  draw_full_edge(canvas, inset_sides(rect, line_width, borders), inner,
                 theme.midlight, borders);
}

void draw_hollow(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const Theme& theme) {
  if (has_area(rect)) {
    fill(canvas, rect, theme.midlight);
    draw_edge(canvas, rect, theme.edge, theme.light);
  }
}

void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& first, const gfx::Color& second, float inset,
               layout::Orientation orientation) {
  constexpr float grooves = 3;
  constexpr float period = 3;
  constexpr float length = 8;
  const bool level = orientation == layout::Orientation::horizontal;
  const float run = level ? rect.width() : rect.height();
  if (!has_area(rect) || run < length + (2 * line_width)) {
    return;
  }
  const float start =
      (level ? rect.x0 : rect.y0) + std::ceil((run - length) / 2);
  const auto line = [&](float along, const gfx::Color& color) {
    fill(canvas,
         level ? gfx::Rect{along, rect.y0 + inset, along + line_width,
                           rect.y1 - inset}
               : gfx::Rect{rect.x0 + inset, along, rect.x1 - inset,
                           along + line_width},
         color);
  };
  for (int i = 0; i < static_cast<int>(grooves); i++) {
    const float along = start + (static_cast<float>(i) * period);
    line(along, first);
    line(along + line_width, second);
  }
}

void draw_thumb(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  // the corners stay free
  gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  fill(canvas, {inside.x0, rect.y0, inside.x1, inside.y0}, theme.mid);
  fill(canvas, {inside.x0, inside.y1, inside.x1, rect.y1}, line_color);
  fill(canvas, {rect.x0, inside.y0, inside.x0, inside.y1}, theme.mid);
  fill(canvas, {inside.x1, inside.y0, rect.x1, inside.y1}, line_color);
  draw_full_edge(canvas, inside, theme.light, theme.edge);
  inside = inside.inset_by_copy(line_width, line_width);
  draw_full_edge(canvas, inside, theme.midlight, theme.mid);
  inside = inside.inset_by_copy(line_width, line_width);
  constexpr float first = 4;
  const bool level = orientation == layout::Orientation::horizontal;
  fill_gradient(
      canvas, inside, theme, level ? short_gradient : middle_gradient, first,
      level ? layout::Orientation::vertical : layout::Orientation::horizontal);
  constexpr float grip_inset = 4;
  draw_grip(canvas, rect, theme.light, theme.edge, grip_inset, orientation);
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
  std::vector<gfx::Line> lines;
  constexpr float half = 0.5F;
  const auto dot = [&](float x, float y) {
    lines.push_back({.p0 = {x, y + half},
                     .p1 = {x + line_width, y + half},
                     .color = color});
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
  canvas.draw_lines(lines, line_width, gfx::Paint::Cap::butt);
}

namespace {

bool is_diagonal(ArrowDirection direction) {
  return direction != ArrowDirection::up && direction != ArrowDirection::down &&
         direction != ArrowDirection::left &&
         direction != ArrowDirection::right;
}

}  // namespace

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side,
                bool blunt) {
  if (!has_area(rect)) {
    return;
  }
  if (is_diagonal(direction)) {
    if (const gfx::Rect box = box_in(rect, {side, side}); has_area(box)) {
      canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
    }
    return;
  }
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  constexpr float longest = 255;
  const float base = std::floor(std::clamp(
      std::min(side, upright ? rect.width() : rect.height()), 1.0F, longest));
  const int steps = static_cast<int>(std::ceil(base / 2));
  const int doubled = blunt ? 1 : 0;
  const auto depth = static_cast<float>(steps + doubled);
  const bool back =
      direction == ArrowDirection::up || direction == ArrowDirection::left;
  // where it cannot stand in the middle, it is half a pixel nearer to where it
  // points
  const auto place = [back](float from, float to, float size, bool along) {
    const float start = (from + to - size) / 2;
    return along && back ? std::floor(start) : std::ceil(start);
  };
  const gfx::Size size =
      upright ? gfx::Size{base, depth} : gfx::Size{depth, base};
  const float left = place(rect.x0, rect.x1, size.w, !upright);
  const float top = place(rect.y0, rect.y1, size.h, upright);
  const gfx::Rect box{left, top, left + size.w, top + size.h};
  // a row across the arrow for each step from its base to its tip
  for (int i = 0; i < steps + doubled; i++) {
    const auto inset = static_cast<float>(std::max(0, i - doubled));
    const float along =
        back ? depth - static_cast<float>(i) - 1 : static_cast<float>(i);
    fill(canvas,
         upright ? gfx::Rect{box.x0 + inset, box.y0 + along, box.x1 - inset,
                             box.y0 + along + 1}
                 : gfx::Rect{box.x0 + along, box.y0 + inset, box.x0 + along + 1,
                             box.y1 - inset},
         color);
  }
}

void draw_pattern(gfx::Canvas& canvas, const gfx::Rect& rect,
                  std::span<const std::string_view> rows, char wanted,
                  const gfx::Color& color) {
  if (!has_area(rect) || rows.empty() || rows.front().empty()) {
    return;
  }
  // each cell begins and ends on a whole pixel, so that no line gets lost
  const auto place = [](float start, float size, std::size_t index,
                        std::size_t count) {
    return start + std::round(size * static_cast<float>(index) /
                              static_cast<float>(count));
  };
  for (std::size_t row = 0; row < rows.size(); row++) {
    const std::string_view cells = rows[row];
    const float top = place(rect.y0, rect.height(), row, rows.size());
    const float bottom = place(rect.y0, rect.height(), row + 1, rows.size());
    std::size_t from = cells.find(wanted);
    while (from != std::string_view::npos) {
      const std::size_t to =
          std::min(cells.find_first_not_of(wanted, from), cells.size());
      fill(canvas,
           gfx::Rect{place(rect.x0, rect.width(), from, cells.size()), top,
                     place(rect.x0, rect.width(), to, cells.size()), bottom},
           color);
      from = cells.find(wanted, to);
    }
  }
}

}  // namespace kde2look::details
