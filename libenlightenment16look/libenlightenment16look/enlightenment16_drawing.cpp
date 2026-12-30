// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenment16look/private/enlightenment16_drawing.hpp>

#include <libenlightenment16look/private/enlightenment16_colors.hpp>
#include <libenlightenment16look/private/enlightenment16_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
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

namespace enlightenment16look::details {

using lookcommon::is_diagonal;
using lookcommon::triangle_in;
using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The font size the lengths of the look are for.
constexpr float base_font_size = 12;

}  // namespace

float scale_of(const text::TextSystem& text) {
  return text.font_size(text::FontRole::plain) / base_font_size;
}

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * scale_of(text));
}

Theme theme_of(const Palette& palette) {
  return make_theme(palette.get(ColorRole::panel_background));
}

Accent accent_of(const Palette& palette) {
  // the shades of the original's blues, as measured
  constexpr float title_top = 1.187F;
  constexpr float face_top = 1.224F;
  constexpr float face_bottom = 1.076F;
  constexpr float flat = 1.069F;
  const gfx::Color base = palette.get(ColorRole::window_tab);
  const Ends face{.top = shade(base, face_top),
                  .bottom = shade(base, face_bottom)};
  return {.base = base,
          .flat = shade(base, flat),
          .title = {.top = shade(base, title_top), .bottom = base},
          .face = face,
          .held = turned(face),
          .text = palette.get(ColorRole::window_text)};
}

Ends ends_of(const gfx::Color& color) {
  constexpr float lighter = 1.187F;
  return {.top = shade(color, lighter), .bottom = color};
}

Ends face_of(const Theme& theme) {
  return {.top = theme.top, .bottom = theme.bottom};
}

Ends turned(const Ends& ends) {
  return {.top = ends.bottom, .bottom = ends.top};
}

gfx::Color focus_color_of(const Palette& palette) {
  // the original shows no focus: a shade that differs from any surface
  constexpr float deep = 0.6F;
  constexpr float bright = 1.5F;
  return shade(accent_of(palette).base, theme_of(palette).dark ? bright : deep);
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

gfx::Paint gradient(const gfx::Rect& rect, const Ends& ends, bool upright) {
  // the first and the last row have the colors themselves
  constexpr float half = 0.5F;
  const gfx::Point from{rect.x0 + half, rect.y0 + half};
  const gfx::Point to{upright ? from.x : rect.x1 - half,
                      upright ? rect.y1 - half : from.y};
  if (!((upright ? to.y - from.y : to.x - from.x) > 0)) {
    return {.color = ends.top};
  }
  return {.gradient = gfx::LinearGradient{
              .p0 = from,
              .p1 = to,
              .stops = {{{.offset = 0, .color = ends.top},
                         {.offset = 1, .color = ends.bottom}}},
              .count = 2}};
}

namespace {

// How far a row of a shape stands back at one side: itself, and the row nearer
// to the corner.
struct Step {
  float at = 0;
  float before = 0;
};

// The row \a index of a corner; past it the side is straight.
Step step_of(std::span<const std::uint8_t> corner, std::size_t index,
             bool round) {
  if (!round) {
    return {};
  }
  const auto at = [corner](std::size_t row) {
    return row < corner.size() ? static_cast<float>(corner[row]) : 0.0F;
  };
  return {.at = at(index), .before = index > 0 ? at(index - 1) : 0};
}

// The rows of a shape from \a y0 to \a y1, not those of its line above or
// below: the line at both sides and what is between.
void draw_rows(gfx::Canvas& canvas, const gfx::Rect& rows, BorderFlags borders,
               const Step& left, const Step& right, const gfx::Color& line,
               const gfx::Paint* paint) {
  gfx::Rect inside = rows;
  if (borders.has(Border::left)) {
    inside.x0 = rows.x0 + std::max(left.at + line_width, left.before);
    fill(canvas, {rows.x0 + left.at, rows.y0, inside.x0, rows.y1}, line);
  }
  if (borders.has(Border::right)) {
    inside.x1 = rows.x1 - std::max(right.at + line_width, right.before);
    fill(canvas, {inside.x1, rows.y0, rows.x1 - right.at, rows.y1}, line);
  }
  if (paint != nullptr) {
    fill(canvas, inside, *paint);
  }
}

// Whether the corner where \a side meets \a end is round: two lines meet there.
bool is_round(const Shape& shape, Border side, Border end) {
  return !shape.corner.empty() && shape.borders.has(side) &&
         shape.borders.has(end) && !shape.square.has(side) &&
         !shape.square.has(end);
}

// How many rows of a shape its corners at \a end take, with one between them
// and the other end.
float corner_rows(const Shape& shape, Border end) {
  return is_round(shape, Border::left, end) ||
                 is_round(shape, Border::right, end)
             ? static_cast<float>(shape.corner.size()) + 1
             : 0;
}

// Draws the rows of a shape next to \a end, which is above or below: its line
// and those of its corners. Takes them off \a rect.
void draw_end(gfx::Canvas& canvas, gfx::Rect& rect, const Shape& shape,
              Border end, const gfx::Color& line, const gfx::Paint* paint) {
  const bool above = end == Border::top;
  const bool left = is_round(shape, Border::left, end);
  const bool right = is_round(shape, Border::right, end);
  const std::size_t count = left || right ? shape.corner.size() : 1;
  for (std::size_t i = 0; i < count && rect.height() >= line_width; i++) {
    gfx::Rect row = rect;
    if (above) {
      row.y1 = rect.y0 = row.y0 + line_width;
    } else {
      row.y0 = rect.y1 = row.y1 - line_width;
    }
    const Step near_left = step_of(shape.corner, i, left);
    const Step near_right = step_of(shape.corner, i, right);
    if (i == 0 && shape.borders.has(end)) {
      fill(canvas,
           {row.x0 + near_left.at, row.y0, row.x1 - near_right.at, row.y1},
           line);
    } else {
      draw_rows(canvas, row, shape.borders, near_left, near_right, line, paint);
    }
  }
}

}  // namespace

void draw_shape(gfx::Canvas& canvas, const gfx::Rect& rect, const Shape& shape,
                const gfx::Color& line, const gfx::Paint* paint) {
  if (!has_area(rect)) {
    return;
  }
  // too small for its corners it is a plain box
  const float above = corner_rows(shape, Border::top);
  const float below = corner_rows(shape, Border::bottom);
  Shape drawn = shape;
  if (rect.width() < 2 * std::max(above, below) ||
      rect.height() < above + below) {
    drawn.corner = {};
  }
  gfx::Rect rest = rect;
  draw_end(canvas, rest, drawn, Border::top, line, paint);
  draw_end(canvas, rest, drawn, Border::bottom, line, paint);
  draw_rows(canvas, rest, drawn.borders, {}, {}, line, paint);
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Shape& shape,
              const Theme& theme, const Ends& face) {
  const gfx::Paint paint =
      gradient(inset_sides(rect, line_width, shape.borders), face);
  draw_shape(canvas, rect, shape, theme.line, &paint);
}

namespace {

constexpr auto right_rows = std::to_array<std::string_view>(
    {"##......", "####....", "######..", "########", "########", "######..",
     "####....", "##......"});
constexpr auto left_rows = std::to_array<std::string_view>(
    {"......##", "....####", "..######", "########", "########", "..######",
     "....####", "......##"});
constexpr auto down_rows = std::to_array<std::string_view>(
    {"########", "########", ".######.", ".######.", "..####..", "..####..",
     "...##...", "...##..."});
constexpr auto up_rows = std::to_array<std::string_view>(
    {"...##...", "...##...", "..####..", "..####..", ".######.", ".######.",
     "########", "########"});
constexpr auto bullet_rows = std::to_array<std::string_view>(
    {"#....", "#.#..", "#.#.#", "#.#.#", "#.#..", "#...."});

std::span<const std::string_view> arrow_rows(ArrowDirection direction) {
  switch (direction) {
    case ArrowDirection::left:
      return left_rows;
    case ArrowDirection::right:
      return right_rows;
    case ArrowDirection::up:
      return up_rows;
    default:
      return down_rows;
  }
}

// A pattern in the middle of \a rect, scaled to whole pixels.
void draw_middle(gfx::Canvas& canvas, const gfx::Rect& rect,
                 std::span<const std::string_view> rows,
                 const gfx::Color& color, float scale) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Size size{
      std::round(static_cast<float>(rows.front().size()) * scale),
      std::round(static_cast<float>(rows.size()) * scale)};
  draw_pattern(canvas, box_in(rect, size), rows, '#', color);
}

}  // namespace

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                float scale) {
  if (!is_diagonal(direction)) {
    draw_middle(canvas, rect, arrow_rows(direction), color, scale);
    return;
  }
  constexpr float corner = 8;
  const float side = std::round(corner * scale);
  if (!has_area(rect)) {
    return;
  }
  if (const gfx::Rect box = box_in(rect, {side, side}); has_area(box)) {
    canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
  }
}

void draw_bullet(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color, float scale) {
  draw_middle(canvas, rect, bullet_rows, color, scale);
}

}  // namespace enlightenment16look::details
