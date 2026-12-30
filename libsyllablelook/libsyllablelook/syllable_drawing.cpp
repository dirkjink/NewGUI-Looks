// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsyllablelook/private/syllable_drawing.hpp>

#include <libsyllablelook/private/syllable_colors.hpp>
#include <libsyllablelook/private/syllable_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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
#include <span>
#include <string_view>

namespace syllablelook::details {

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

void draw_halves(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& first,
                 const gfx::Color& last, BorderFlags borders) {
  constexpr BorderFlags before = BorderFlags(Border::left) | Border::top;
  constexpr BorderFlags after = BorderFlags(Border::right) | Border::bottom;
  gfx::Rect edge = rect;
  draw_lines(canvas, edge, first, borders & before);
  edge = rect;
  draw_lines(canvas, edge, last, borders & after);
  rect = inset_sides(rect, line_width, borders);
}

void draw_edges(gfx::Canvas& canvas, gfx::Rect& rect, const Face& face,
                BorderFlags borders) {
  draw_halves(canvas, rect, face.outer_first, face.outer_last, borders);
  // of the inner line, the first half has both corners
  constexpr BorderFlags before = BorderFlags(Border::left) | Border::top;
  constexpr BorderFlags after = BorderFlags(Border::right) | Border::bottom;
  gfx::Rect edge = rect;
  draw_lines(canvas, edge, face.inner_last, borders & after);
  edge = rect;
  draw_lines(canvas, edge, face.inner_first, borders & before);
  rect = inset_sides(rect, line_width, borders);
}

void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
               BorderFlags borders) {
  if (has_area(rect)) {
    gfx::Rect inside = rect;
    draw_edges(canvas, inside, face, borders);
    fill(canvas, inside, face.inside);
  }
}

void draw_plate(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                const gfx::Color& inside, bool held) {
  if (has_area(rect)) {
    gfx::Rect rest = rect;
    draw_halves(canvas, rest, held ? theme.shadow : theme.light,
                held ? theme.light : theme.shadow);
    fill(canvas, rest, inside);
  }
}

void draw_groove(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                 BorderFlags borders) {
  draw_halves(canvas, rect, theme.shadow, theme.light, borders);
  draw_halves(canvas, rect, theme.light, theme.shadow, borders);
}

void draw_focus(gfx::Canvas& canvas, gfx::Rect& rect, BorderFlags borders) {
  draw_lines(canvas, rect, focus_green, borders);
}

namespace {

constexpr auto tick_rows =
    std::to_array<std::string_view>({"......#", ".....##", "#...###", "##.###.",
                                     "#####..", ".###...", "..#...."});
constexpr auto cross_rows = std::to_array<std::string_view>(
    {"##.....##", ".##...##.", "..##.##..", "...###...", "...###...",
     "..##.##..", ".##...##.", "##.....##"});
constexpr auto small_cross_rows = std::to_array<std::string_view>(
    {"##...##", ".##.##.", "..###..", "..###..", ".##.##.", "##...##"});
constexpr auto open_rows = std::to_array<std::string_view>(
    {".###########.", "#...........#", "#...........#", "#...........#",
     "#...........#", "#...........#", "#.#########.#", "#...........#",
     "#...........#", "#...........#", "#...........#", "#...........#",
     ".###########."});
constexpr auto closed_rows = std::to_array<std::string_view>(
    {".###########.", "#...........#", "#.....#.....#", "#.....#.....#",
     "#.....#.....#", "#.....#.....#", "#.#########.#", "#.....#.....#",
     "#.....#.....#", "#.....#.....#", "#.....#.....#", "#...........#",
     ".###########."});

// The place of a pattern in the middle of \a rect, scaled to whole pixels.
gfx::Rect middle_of(const gfx::Rect& rect,
                    std::span<const std::string_view> rows, float scale) {
  return box_in(rect,
                {std::round(static_cast<float>(rows.front().size()) * scale),
                 std::round(static_cast<float>(rows.size()) * scale)});
}

bool is_diagonal(ArrowDirection direction) {
  return direction != ArrowDirection::up && direction != ArrowDirection::down &&
         direction != ArrowDirection::left &&
         direction != ArrowDirection::right;
}

}  // namespace

namespace {

// An arrow up, down, to the left or to the right.
void draw_steps(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float scale,
                int rows) {
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const bool tip_first =
      direction == ArrowDirection::up || direction == ArrowDirection::left;
  const auto count = static_cast<float>(rows);
  const float across = (2 * count) - 1;
  const float wide = std::round(across * scale);
  const float deep = std::round(count * scale);
  const gfx::Rect box =
      box_in(rect, upright ? gfx::Size{wide, deep} : gfx::Size{deep, wide});
  // each row begins and ends on a whole pixel, so that none gets lost
  const float x_step = box.width() / (upright ? across : count);
  const float y_step = box.height() / (upright ? count : across);
  for (int row = 0; row < rows; row++) {
    const auto depth = static_cast<float>(row);
    const auto from = static_cast<float>(tip_first ? rows - 1 - row : row);
    const gfx::Rect cells =
        upright ? gfx::Rect{from, depth, across - from, depth + 1}
                : gfx::Rect{depth, from, depth + 1, across - from};
    fill(canvas,
         {box.x0 + std::round(cells.x0 * x_step),
          box.y0 + std::round(cells.y0 * y_step),
          box.x0 + std::round(cells.x1 * x_step),
          box.y0 + std::round(cells.y1 * y_step)},
         color);
  }
}

}  // namespace

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float scale,
                int rows) {
  if (!is_diagonal(direction)) {
    if (has_area(rect)) {
      draw_steps(canvas, rect, direction, color, scale, rows);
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

void draw_sign(gfx::Canvas& canvas, const gfx::Rect& rect,
               std::span<const std::string_view> rows, const gfx::Color& color,
               float scale) {
  draw_pattern(canvas, middle_of(rect, rows, scale), rows, '#', color);
}

void draw_button_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                       ArrowDirection direction, const Theme& theme,
                       bool disabled, float scale, int rows) {
  if (!disabled || theme.dark) {
    draw_arrow(canvas, rect, direction, disabled ? theme.gray_arrow : theme.ink,
               scale, rows);
    return;
  }
  // as measured, the light copy is to the right of where the arrow usually is,
  // and the gray one above that place
  draw_arrow(canvas, rect.offset_by_copy(line_width, 0), direction, theme.light,
             scale, rows);
  draw_arrow(canvas, rect.offset_by_copy(0, -line_width), direction,
             theme.gray_arrow, scale, rows);
}

void draw_grips(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                bool upright) {
  // each is a dark line and a light one
  constexpr int count = 3;
  constexpr float step = 5;
  constexpr float length = 6;
  constexpr float thick = 2 * line_width;
  constexpr float all = (step * (count - 1)) + thick;
  const gfx::Size size =
      upright ? gfx::Size{length, all} : gfx::Size{all, length};
  // and there is some of the handle around them
  constexpr float room = 4;
  if (!has_area(rect) || rect.width() < size.w + room ||
      rect.height() < size.h + room) {
    return;
  }
  const gfx::Rect place = box_in(rect, size);
  for (int i = 0; i < count; i++) {
    const float along = static_cast<float>(i) * step;
    if (upright) {
      const float y = place.y0 + along;
      fill(canvas, {place.x0, y, place.x1, y + line_width}, theme.shadow);
      fill(canvas, {place.x0, y + line_width, place.x1, y + thick},
           theme.light);
    } else {
      const float x = place.x0 + along;
      fill(canvas, {x, place.y0, x + line_width, place.y1}, theme.shadow);
      fill(canvas, {x + line_width, place.y0, x + thick, place.y1},
           theme.light);
    }
  }
}

void draw_cross(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                bool disabled, bool small, float scale) {
  if (!has_area(rect)) {
    return;
  }
  const std::span<const std::string_view> rows =
      small ? std::span<const std::string_view>(small_cross_rows)
            : std::span<const std::string_view>(cross_rows);
  // to the right of the middle where that is no whole pixel
  gfx::Rect place = middle_of(rect, rows, scale);
  place.offset_by(rect.x1 - place.x1 > place.x0 - rect.x0 ? line_width : 0, 0);
  if (disabled && !theme.dark) {
    // as measured, the light copy has the usual place, and the gray one moves
    draw_pattern(canvas, place, rows, '#', theme.light);
    place.offset_by(-line_width, -line_width);
  }
  draw_pattern(canvas, place, rows, '#', disabled ? theme.gray : theme.ink);
}

void draw_tick(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_sign(canvas, rect, tick_rows, color, scale);
  }
}

void draw_latch(gfx::Canvas& canvas, const gfx::Rect& rect, bool expanded,
                const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_sign(canvas, rect,
              expanded ? std::span<const std::string_view>(open_rows)
                       : std::span<const std::string_view>(closed_rows),
              color, scale);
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

}  // namespace syllablelook::details
