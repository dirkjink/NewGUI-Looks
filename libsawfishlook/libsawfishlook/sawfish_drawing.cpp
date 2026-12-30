// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsawfishlook/private/sawfish_drawing.hpp>

#include <libsawfishlook/private/sawfish_colors.hpp>
#include <libsawfishlook/private/sawfish_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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
#include <span>
#include <string_view>

namespace sawfishlook::details {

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
  return {.color = palette.get(ColorRole::menu_selected_background),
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
  // the first row has the first color itself, the last one the last
  constexpr float half = 0.5F;
  const gfx::Point start{rect.x0 + half, rect.y0 + half};
  const gfx::Point end = face.level ? gfx::Point{rect.x1 - half, start.y}
                                    : gfx::Point{start.x, rect.y1 - half};
  return {.gradient = gfx::LinearGradient{
              .p0 = start,
              .p1 = end,
              .stops = {{{.offset = 0, .color = face.from},
                         {.offset = middle_place, .color = face.middle},
                         {.offset = end_place, .color = face.to}}},
              .count = 3}};
}

}  // namespace

void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face) {
  if (!has_area(rect)) {
    return;
  }
  const float length = face.level ? rect.width() : rect.height();
  if (length <= 1) {
    fill(canvas, rect, face.middle);
    return;
  }
  // a surface that is too small has no light line
  constexpr float room = 4;
  if (face.raised && std::min(rect.width(), rect.height()) >= room) {
    const gfx::Rect inside{rect.x0 + line_width, rect.y0 + line_width, rect.x1,
                           rect.y1};
    fill(canvas, {rect.x0, rect.y0, rect.x1, inside.y0}, face.high);
    fill(canvas, {rect.x0, inside.y0, inside.x0, rect.y1}, face.high);
    fill(canvas, inside, gradient(inside, face));
    return;
  }
  fill(canvas, rect, gradient(rect, face));
}

Face across(const Face& face, layout::Orientation orientation) {
  Face turned = face;
  turned.level = orientation == layout::Orientation::vertical;
  return turned;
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
    {"....#", "...##", "..###", ".####", "#####", ".####", "..###", "...##",
     "....#"});
constexpr auto right_rows = std::to_array<std::string_view>(
    {"#....", "##...", "###..", "####.", "#####", "####.", "###..", "##...",
     "#...."});
constexpr auto up_rows = std::to_array<std::string_view>(
    {"....#....", "...###...", "..#####..", ".#######.", "#########"});
constexpr auto down_rows = std::to_array<std::string_view>(
    {"#########", ".#######.", "..#####..", "...###...", "....#...."});
// the cross of the button that closes
constexpr auto cross_rows = std::to_array<std::string_view>(
    {"##.##", "#####", ".###.", "#####", "##.##"});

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

void draw_cross(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_pattern(canvas, middle_of(rect, cross_rows, scale), cross_rows, '#',
                 color);
  }
}

}  // namespace sawfishlook::details
