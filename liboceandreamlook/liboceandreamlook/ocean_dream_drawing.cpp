// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboceandreamlook/private/ocean_dream_drawing.hpp>

#include <liboceandreamlook/private/ocean_dream_colors.hpp>
#include <liboceandreamlook/private/ocean_dream_control_look.hpp>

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
#include <cstdint>
#include <span>
#include <string_view>

namespace oceandreamlook::details {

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
  return make_theme(palette.get(ColorRole::panel_background),
                    palette.get(ColorRole::status_bar));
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

void draw_outline(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                  BorderFlags borders) {
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (has_area(rect)) {
    // each line ends where the one beside it begins, which leaves out the pixel
    // in the corner
    const auto draw = [&](Border side, const gfx::Rect& line) {
      if (borders.has(side)) {
        fill(canvas, line, color);
      }
    };
    draw(Border::top, {inner.x0, rect.y0, inner.x1, rect.y0 + line_width});
    draw(Border::bottom, {inner.x0, rect.y1 - line_width, inner.x1, rect.y1});
    draw(Border::left, {rect.x0, inner.y0, rect.x0 + line_width, inner.y1});
    draw(Border::right, {rect.x1 - line_width, inner.y0, rect.x1, inner.y1});
  }
  rect = inner;
}

void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
               BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  fill(canvas, rect, face.color);
  constexpr BorderFlags first = BorderFlags(Border::left) | Border::top;
  constexpr BorderFlags last = BorderFlags(Border::right) | Border::bottom;
  // the light edge goes on in the corners where the two meet
  gfx::Rect edge = rect;
  draw_lines(canvas, edge, face.shade, borders & (face.sunken ? first : last));
  edge = rect;
  draw_lines(canvas, edge, face.light, borders & (face.sunken ? last : first));
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
              BorderFlags borders) {
  gfx::Rect inside = rect;
  draw_outline(canvas, inside, face.line, borders);
  draw_face(canvas, inside, face, borders);
}

void fill_rounded(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color) {
  gfx::Rect inside = rect;
  draw_outline(canvas, inside, color);
  fill(canvas, inside, color);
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

constexpr auto tick_rows = std::to_array<std::string_view>(
    {"......#.", "......#5", ".....##.", "....##..", "55.5#...", "##5#5...",
     ".5##....", "...#...."});
constexpr auto open_rows = std::to_array<std::string_view>(
    {"#########", ".#ooooo#.", "..#ooo#..", "...#o#...", "....#...."});
constexpr auto closed_rows = std::to_array<std::string_view>(
    {"#....", "##...", "#o#..", "#oo#.", "#ooo#", "#oo#.", "#o#..", "##...",
     "#...."});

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
  const gfx::Rect place = middle_of(rect, rows, scale);
  draw_pattern(canvas, place, rows, '#', color);
  constexpr float parts = 10;
  for (char part = '1'; part <= '9'; part++) {
    draw_pattern(
        canvas, place, rows, part,
        color.with_alpha(color.a * static_cast<float>(part - '0') / parts));
  }
}

void draw_square(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color, float scale) {
  constexpr float size = 5;
  if (has_area(rect)) {
    const float side = std::round(size * scale);
    fill(canvas, box_in(rect, {side, side}), color);
  }
}

void draw_grips(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
                bool upright) {
  // a dark and a light line each, the second one a pixel further on
  constexpr int count = 3;
  constexpr float step = 3;
  constexpr float length = 6;
  constexpr gfx::Size level{(step * (count - 1)) + 2, length + 1};
  const gfx::Size size = upright ? gfx::Size{level.h, level.w} : level;
  if (!has_area(rect) || rect.width() < size.w + (2 * field_inset) ||
      rect.height() < size.h + (2 * field_inset)) {
    return;
  }
  const gfx::Rect place = box_in(rect, size);
  for (int i = 0; i < count; i++) {
    const float along = static_cast<float>(i) * step;
    const gfx::Rect grip =
        upright ? gfx::Rect{place.x0, place.y0 + along, place.x0 + length,
                            place.y0 + along + 1}
                : gfx::Rect{place.x0 + along, place.y0, place.x0 + along + 1,
                            place.y0 + length};
    fill(canvas, grip, face.shade);
    fill(canvas, grip.offset_by_copy(1, 1), face.light);
  }
}

void draw_tick(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_sign(canvas, rect, tick_rows, color, scale);
  }
}

void draw_latch(gfx::Canvas& canvas, const gfx::Rect& rect, bool expanded,
                const gfx::Color& line, const gfx::Color& inside, float scale) {
  if (!has_area(rect)) {
    return;
  }
  const std::span<const std::string_view> rows =
      expanded ? std::span<const std::string_view>(open_rows)
               : std::span<const std::string_view>(closed_rows);
  const gfx::Rect place = middle_of(rect, rows, scale);
  draw_pattern(canvas, place, rows, 'o', inside);
  draw_pattern(canvas, place, rows, '#', line);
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

}  // namespace oceandreamlook::details
