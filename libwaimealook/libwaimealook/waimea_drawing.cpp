// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwaimealook/private/waimea_drawing.hpp>

#include <libwaimealook/private/waimea_colors.hpp>
#include <libwaimealook/private/waimea_control_look.hpp>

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

#include <array>
#include <cmath>
#include <span>
#include <string_view>

namespace waimealook::details {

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
  return {.color = palette.get(ColorRole::window_tab),
          .text = palette.get(ColorRole::window_text)};
}

gfx::Color mark_color_of(const Palette& palette) {
  return mark_on(theme_of(palette), accent_of(palette).color);
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

namespace {

gfx::Paint gradient(const gfx::Rect& rect, const Face& face) {
  // across the lines that join the other two corners; the first color is that
  // of the whole first pixel, as in the original
  constexpr float half = 0.5F;
  const gfx::Point start{rect.x1 - half, rect.y0 + half};
  const float width = rect.width();
  const float height = rect.height();
  gfx::Point end{start.x - rect.width(), start.y};
  if (!face.level) {
    const float part = 2 / ((1 / (width * width)) + (1 / (height * height)));
    end = {start.x - (part / width), start.y + (part / height)};
  }
  return {.gradient =
              gfx::LinearGradient{.p0 = start,
                                  .p1 = end,
                                  .stops = {{{.offset = 0, .color = face.from},
                                             {.offset = 1, .color = face.to}}},
                                  .count = 2}};
}

}  // namespace

void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, gradient(rect, face));
  }
}

void draw_disk(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
               const gfx::Color& line) {
  if (!has_area(rect)) {
    return;
  }
  canvas.fill_ellipse(rect, {.color = line});
  if (const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
      has_area(inside)) {
    canvas.fill_ellipse(inside, gradient(inside, face));
  }
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
              const gfx::Color& line, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, line, borders);
  draw_face(canvas, inside, face);
}

namespace {

constexpr auto left_rows = std::to_array<std::string_view>(
    {"...#", "..#.", ".#..", "#...", ".#..", "..#.", "...#"});
constexpr auto right_rows = std::to_array<std::string_view>(
    {"#...", ".#..", "..#.", "...#", "..#.", ".#..", "#..."});
constexpr auto up_rows = std::to_array<std::string_view>(
    {"...#...", "..#.#..", ".#...#.", "#.....#"});
constexpr auto down_rows = std::to_array<std::string_view>(
    {"#.....#", ".#...#.", "..#.#..", "...#..."});
// as measured
constexpr auto submenu_rows = std::to_array<std::string_view>(
    {"#....", ".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#...",
     "#...."});
constexpr auto cross_rows =
    std::to_array<std::string_view>({"#.....#", ".#...#.", "..#.#..", "...#...",
                                     "..#.#..", ".#...#.", "#.....#"});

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

// The place of a pattern in the middle of \a rect, scaled to whole pixels.
gfx::Rect middle_of(const gfx::Rect& rect,
                    std::span<const std::string_view> rows, float scale) {
  return box_in(rect,
                {std::round(static_cast<float>(rows.front().size()) * scale),
                 std::round(static_cast<float>(rows.size()) * scale)});
}

}  // namespace

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                float scale) {
  if (!is_diagonal(direction)) {
    if (has_area(rect)) {
      const std::span<const std::string_view> rows = arrow_rows(direction);
      draw_pattern(canvas, middle_of(rect, rows, scale), rows, '#', color);
    }
    return;
  }
  constexpr float corner = 6;
  const float side = std::round(corner * scale);
  if (!has_area(rect)) {
    return;
  }
  if (const gfx::Rect box = box_in(rect, {side, side}); has_area(box)) {
    canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
  }
}

void draw_submenu_sign(gfx::Canvas& canvas, const gfx::Rect& rect,
                       const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_pattern(canvas, middle_of(rect, submenu_rows, scale), submenu_rows,
                 '#', color);
  }
}

void draw_cross(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_pattern(canvas, middle_of(rect, cross_rows, scale), cross_rows, '#',
                 color);
  }
}

}  // namespace waimealook::details
