// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowmakerlook/private/windowmaker_drawing.hpp>

#include <libwindowmakerlook/private/windowmaker_colors.hpp>
#include <libwindowmakerlook/private/windowmaker_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <span>
#include <string_view>

namespace windowmakerlook::details {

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

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

gfx::Paint gradient(const gfx::Rect& rect, const gfx::Color& from,
                    const gfx::Color& to) {
  return {
      .gradient = gfx::LinearGradient{
          .p0 = {rect.x0, rect.y0},
          .p1 = {rect.x1, rect.y0},
          .stops = {{{.offset = 0, .color = from}, {.offset = 1, .color = to}}},
          .count = 2}};
}

namespace {

constexpr BorderFlags upper_sides = BorderFlags(Border::left) | Border::top;

// The lines of a box: the outer and the inner one above and at the left, then
// those on the other sides.
struct Lines {
  gfx::Color upper{};
  std::optional<gfx::Color> upper_inner;
  std::optional<gfx::Color> lower_inner;
  gfx::Color lower{};
};

Lines lines_of(const Theme& theme, Relief relief) {
  switch (relief) {
    case Relief::raised:
      return {.upper = theme.light,
              .upper_inner = std::nullopt,
              .lower_inner = theme.shadow,
              .lower = line_color};
    case Relief::pressed:
      return {.upper = line_color,
              .upper_inner = std::nullopt,
              .lower_inner = std::nullopt,
              .lower = theme.light};
    case Relief::sunk:
      return {.upper = theme.shadow,
              .upper_inner = line_color,
              .lower_inner = theme.paper,
              .lower = theme.light};
    case Relief::field:
      return {.upper = theme.shadow,
              .upper_inner = theme.shadow,
              .lower_inner = theme.paper,
              .lower = theme.light};
    case Relief::etched:
      return {.upper = theme.shadow,
              .upper_inner = theme.light,
              .lower_inner = theme.shadow,
              .lower = theme.light};
    case Relief::trough:
      return {.upper = line_color,
              .upper_inner = theme.paper,
              .lower_inner = theme.paper,
              .lower = line_color};
  }
  return {.upper = line_color,
          .upper_inner = std::nullopt,
          .lower_inner = std::nullopt,
          .lower = line_color};
}

}  // namespace

void draw_edge(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
               Relief relief, BorderFlags borders) {
  const Lines lines = lines_of(theme, relief);
  const BorderFlags upper = borders & upper_sides;
  const BorderFlags lower = borders & ~upper_sides;
  gfx::Rect line = rect;
  draw_lines(canvas, line, lines.upper, upper);
  line = rect;
  draw_lines(canvas, line, lines.lower, lower);
  rect = inset_sides(rect, line_width, borders);
  const gfx::Rect inner = rect;
  if (lines.upper_inner.has_value()) {
    line = inner;
    draw_lines(canvas, line, *lines.upper_inner, upper);
    rect = inset_sides(rect, line_width, upper);
  }
  if (lines.lower_inner.has_value()) {
    line = inner;
    draw_lines(canvas, line, *lines.lower_inner, lower);
    rect = inset_sides(rect, line_width, lower);
  }
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
              Relief relief, const gfx::Color& face, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  fill(canvas, rect, face);
  gfx::Rect edge = rect;
  draw_edge(canvas, edge, theme, relief, borders);
}

namespace {

// The dimple: black, dark and light
constexpr auto dimple_rows =
    std::to_array<std::string_view>({".a###..", "a#aaaa.", "#aa....", "#a..WW.",
                                     "#a.WWW.", ".a.WW..", "......."});

// The outlined triangles: black, dark and light
constexpr auto right_rows = std::to_array<std::string_view>(
    {"#a.....", "#.aa...", "#...aa.", "#.....W", "#....W.", "#..WW..",
     "#.W....", "#W....."});
constexpr auto down_rows =
    std::to_array<std::string_view>({"#######", "a.....W", ".a...W.", ".a...W.",
                                     "..a.W..", "..a.W..", "...a..."});
constexpr auto up_rows =
    std::to_array<std::string_view>({"...#...", "..#.W..", "..#.W..", ".#...W.",
                                     ".#...W.", "#.....W", "WWWWWWW"});

std::span<const std::string_view> triangle_rows(ArrowDirection direction) {
  switch (direction) {
    case ArrowDirection::down:
      return down_rows;
    case ArrowDirection::up:
      return up_rows;
    default:
      return right_rows;
  }
}

}  // namespace

void draw_dimple(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const Theme& theme) {
  constexpr gfx::Size size{7, 7};
  if (!has_area(rect) || rect.width() < size.w || rect.height() < size.h) {
    return;
  }
  const gfx::Rect place = box_in(rect, size);
  draw_pattern(canvas, place, dimple_rows, '#', line_color);
  draw_pattern(canvas, place, dimple_rows, 'a', theme.shadow);
  draw_pattern(canvas, place, dimple_rows, 'W', theme.light);
}

void draw_triangle(gfx::Canvas& canvas, const gfx::Rect& rect,
                   const Theme& theme, ArrowDirection direction, bool disabled,
                   float scale) {
  const std::span<const std::string_view> rows = triangle_rows(direction);
  const gfx::Rect place =
      box_in(rect, {std::round(static_cast<float>(rows.front().size()) * scale),
                    std::round(static_cast<float>(rows.size()) * scale)});
  draw_pattern(canvas, place, rows, 'W', theme.light);
  // in dark colors the black line could not be seen
  const gfx::Color dim = theme.dark ? theme.gray : theme.shadow;
  draw_pattern(canvas, place, rows, 'a', dim);
  draw_pattern(canvas, place, rows, '#', disabled ? dim : theme.ink);
}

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
  const float depth = static_cast<float>(half) + 1;
  const gfx::Rect box =
      box_in(rect, upright ? gfx::Size{base, depth} : gfx::Size{depth, base});
  const bool back =
      direction == ArrowDirection::up || direction == ArrowDirection::left;
  // a row across the arrow for each step from its base to its tip
  for (int i = 0; i <= half; i++) {
    const auto inset = static_cast<float>(i);
    const float along = back ? depth - inset - 1 : inset;
    fill(canvas,
         upright ? gfx::Rect{box.x0 + inset, box.y0 + along, box.x1 - inset,
                             box.y0 + along + 1}
                 : gfx::Rect{box.x0 + along, box.y0 + inset, box.x0 + along + 1,
                             box.y1 - inset},
         color);
  }
}

}  // namespace windowmakerlook::details
