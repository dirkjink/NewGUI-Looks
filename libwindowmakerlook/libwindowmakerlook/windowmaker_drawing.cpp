// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowmakerlook/private/windowmaker_drawing.hpp>

#include <libwindowmakerlook/private/windowmaker_colors.hpp>
#include <libwindowmakerlook/private/windowmaker_control_look.hpp>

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
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace windowmakerlook::details {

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

float scale_of(const text::TextSystem& text) {
  return text.font_size(text::FontRole::plain) / base_font_size;
}

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * scale_of(text));
}

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
}

float line_height(const text::TextSystem& text) {
  const text::FontHeight height = text.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading);
}

Theme theme_of(const Palette& palette) {
  return make_theme(palette.get(ColorRole::panel_background));
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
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
          .p1 = {rect.x1, rect.y0},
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

void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color) {
  // a view's size is not bounded, a screen's is
  constexpr float longest = 8192;
  constexpr float least = 2;
  if (!has_area(rect) || rect.width() < least || rect.height() < least) {
    return;
  }
  const auto width = static_cast<std::int32_t>(std::min(rect.width(), longest));
  const auto height =
      static_cast<std::int32_t>(std::min(rect.height(), longest));
  const auto dot = [&](std::int32_t across, std::int32_t down) {
    const float x = rect.x0 + static_cast<float>(across);
    const float y = rect.y0 + static_cast<float>(down);
    fill(canvas, gfx::Rect{x, y, x + line_width, y + line_width}, color);
  };
  // the line goes on around the corners, so that each side begins with a dot or
  // with a gap
  const std::int32_t right = width - 1;
  const std::int32_t bottom = height - 1;
  for (std::int32_t x = 0; x < width; x += 2) {
    dot(x, 0);
  }
  for (std::int32_t x = bottom % 2; x < width; x += 2) {
    dot(x, bottom);
  }
  for (std::int32_t y = 2; y < bottom; y += 2) {
    dot(0, y);
  }
  for (std::int32_t y = right % 2 == 0 ? 2 : 1; y < bottom; y += 2) {
    dot(right, y);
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

}  // namespace windowmakerlook::details
