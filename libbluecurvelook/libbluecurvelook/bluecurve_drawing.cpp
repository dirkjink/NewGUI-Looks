// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbluecurvelook/private/bluecurve_drawing.hpp>

#include <libbluecurvelook/private/bluecurve_colors.hpp>
#include <libbluecurvelook/private/bluecurve_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/path.hpp>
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
#include <cstdint>

namespace bluecurvelook::details {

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

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

gfx::Color sign_color_of(const Theme& theme, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return theme.gray;
  }
  return flags.has_any(ControlState::hover | ControlState::clicked)
             ? theme.ink
             : theme.sign;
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

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, paint);
  }
}

gfx::Paint gradient(const gfx::Rect& rect, const gfx::Color& from,
                    const gfx::Color& to) {
  return {
      .gradient = gfx::LinearGradient{
          .p0 = {rect.x0, rect.y0},
          .p1 = {rect.x0, rect.y1},
          .stops = {{{.offset = 0, .color = from}, {.offset = 1, .color = to}}},
          .count = 2}};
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

void draw_edges(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& upper,
                const gfx::Color& lower, BorderFlags borders) {
  constexpr BorderFlags lit = BorderFlags(Border::left) | Border::top;
  // the light ones reach into the corners
  gfx::Rect inner = rect;
  draw_lines(canvas, inner, upper, borders & lit);
  draw_lines(canvas, inner, lower, borders & ~lit);
  rect = inner;
}

void draw_raised(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                 const gfx::Color& face, bool sunk, BorderFlags borders) {
  gfx::Rect body = rect;
  draw_lines(canvas, body, theme.line, borders);
  fill(canvas, body, face);
  draw_edges(canvas, body, sunk ? theme.edge : theme.light,
             sunk ? theme.light : theme.edge, borders);
}

void draw_colored(gfx::Canvas& canvas, gfx::Rect rect, const gfx::Color& color,
                  const gfx::Color& line, const gfx::Color& rim, float last) {
  constexpr float first = 0.92F;
  constexpr float light = 1.622F;
  draw_lines(canvas, rect, line);
  draw_edges(canvas, rect, shade(color, light), rim);
  fill(canvas, rect, gradient(rect, shade(color, first), shade(color, last)));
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
    fill(canvas, gfx::Rect{x, y, x + line_width, y + line_width}, color);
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

void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
               layout::Orientation orientation, int most) {
  if (!has_area(rect)) {
    return;
  }
  const bool upright = orientation == layout::Orientation::vertical;
  // the edges of the thumb stay free
  constexpr float room = 6;
  constexpr float longest = 5;
  const float period = upright ? 5 : 4;
  const float length = upright ? rect.height() : rect.width();
  const float size =
      std::min(longest, (upright ? rect.width() : rect.height()) - 2);
  const float fitting = std::floor((length - room) / period);
  const int count = static_cast<int>(
      std::clamp(fitting, 0.0F, static_cast<float>(std::max(most, 0))));
  if (count == 0 || size < 2) {
    return;
  }
  const auto steps = static_cast<int>(size);
  const float run = (static_cast<float>(count - 1) * period) + size;
  const gfx::Rect area =
      box_in(rect, upright ? gfx::Size{size + 1, run} : gfx::Size{run, size});
  for (int i = 0; i < count; i++) {
    const float along = static_cast<float>(i) * period;
    const float x = area.x0 + (upright ? 0 : along);
    const float y = area.y0 + (upright ? along : 0);
    for (int step = 0; step < steps; step++) {
      const float left = x + static_cast<float>(steps - 1 - step);
      const float top = y + static_cast<float>(step);
      fill(canvas, gfx::Rect{left, top, left + 1, top + 1}, theme.soft);
      fill(canvas, gfx::Rect{left + 1, top, left + 2, top + 1}, theme.light);
    }
  }
}

namespace {

bool is_diagonal(ArrowDirection direction) {
  return direction != ArrowDirection::up && direction != ArrowDirection::down &&
         direction != ArrowDirection::left &&
         direction != ArrowDirection::right;
}

}  // namespace

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side) {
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
  const float room = std::min(side, upright ? rect.width() : rect.height()) - 1;
  constexpr float longest = 255;
  const int half =
      static_cast<int>(std::floor(std::clamp(room, 0.0F, longest) / 2));
  const float base = static_cast<float>(2 * half) + 1;
  const float depth = static_cast<float>(half) + 2;
  const gfx::Rect box =
      box_in(rect, upright ? gfx::Size{base, depth} : gfx::Size{depth, base});
  // a row across the arrow, \a from the one end of its base, \a at the base
  const auto draw_row = [&](float from, float to, float at) {
    const bool back =
        direction == ArrowDirection::up || direction == ArrowDirection::left;
    const float along = back ? depth - at - 1 : at;
    fill(canvas,
         upright ? gfx::Rect{box.x0 + from, box.y0 + along, box.x0 + to,
                             box.y0 + along + 1}
                 : gfx::Rect{box.x0 + along, box.y0 + from, box.x0 + along + 1,
                             box.y0 + to},
         color);
  };
  // the base has a notch between two points, and the larger the arrow is the
  // deeper it is
  const float point = half > 2 ? 1 : 0;
  draw_row(point, point + 1, 0);
  draw_row(base - point - 1, base - point, 0);
  const bool deep = half > 3;
  if (deep) {
    constexpr float shoulder = 3;
    draw_row(0, shoulder, 1);
    draw_row(base - shoulder, base, 1);
  }
  for (int i = deep ? 1 : 0; i <= half; i++) {
    const auto inset = static_cast<float>(i);
    draw_row(inset, base - inset, inset + 1);
  }
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  constexpr float measured = 13;
  const float unit = std::min(box.width(), box.height()) / measured;
  // from the end of the short stroke on, clockwise; both get thinner
  constexpr auto outline = std::to_array<gfx::Point>({{2, 7.4F},
                                                      {4.5F, 6.5F},
                                                      {5.7F, 7.8F},
                                                      {9, 2.8F},
                                                      {10.5F, 3.2F},
                                                      {9.8F, 5.6F},
                                                      {8.2F, 7.6F},
                                                      {6.9F, 11},
                                                      {5.9F, 11}});
  gfx::Path mark;
  for (const gfx::Point& point : outline) {
    const gfx::Point at{box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
    if (mark.is_empty()) {
      mark.move_to(at);
    } else {
      mark.line_to(at);
    }
  }
  mark.close();
  canvas.fill_path(mark, {.color = color});
}

}  // namespace bluecurvelook::details
