// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde1look/private/kde1_drawing.hpp>

#include <libkde1look/private/kde1_colors.hpp>
#include <libkde1look/private/kde1_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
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

namespace kde1look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The font size at which KDE was measured.
constexpr float theme_font_size = 12;

// The check mark, whose strokes are three pixels high
constexpr auto check_mark =
    std::to_array<std::string_view>({"......#", ".....##", "#...###", "##.###.",
                                     "#####..", ".###...", "..#...."});

// The colors of an edge's lines: above and at the left, below and at the right.
struct Lines {
  gfx::Color upper{};
  gfx::Color lower{};
};

void draw_line_pair(gfx::Canvas& canvas, gfx::Rect& rect, const Lines& lines,
                    BorderFlags borders) {
  constexpr BorderFlags first = BorderFlags(Border::top) | Border::left;
  constexpr BorderFlags second = BorderFlags(Border::bottom) | Border::right;
  gfx::Rect upper = inset_sides(rect, line_width, borders & second);
  draw_lines(canvas, upper, lines.upper, borders & first);
  gfx::Rect lower = rect;
  draw_lines(canvas, lower, lines.lower, borders & second);
  rect = inset_sides(rect, line_width, borders);
}

// Line \a i, from the tip on, of an arrow \a depth high that fills \a box. In a
// corner its two sides are the arrow's; there the lines go away from it.
gfx::Rect arrow_line(const gfx::Rect& box, ArrowDirection direction,
                     float depth, float i) {
  const float from = depth - 1 - i;
  const float to = depth + i;
  switch (direction) {
    case ArrowDirection::up:
      return {box.x0 + from, box.y0 + i, box.x0 + to, box.y0 + i + 1};
    case ArrowDirection::down:
      return {box.x0 + from, box.y1 - i - 1, box.x0 + to, box.y1 - i};
    case ArrowDirection::left:
      return {box.x0 + i, box.y0 + from, box.x0 + i + 1, box.y0 + to};
    case ArrowDirection::right:
      return {box.x1 - i - 1, box.y0 + from, box.x1 - i, box.y0 + to};
    case ArrowDirection::left_up:
      return {box.x0, box.y0 + i, box.x1 - i, box.y0 + i + 1};
    case ArrowDirection::right_up:
      return {box.x0 + i, box.y0 + i, box.x1, box.y0 + i + 1};
    case ArrowDirection::right_down:
      return {box.x0 + i, box.y1 - i - 1, box.x1, box.y1 - i};
    case ArrowDirection::left_down:
      return {box.x0, box.y1 - i - 1, box.x1 - i, box.y1 - i};
  }
  return {};
}

// The place of an arrow of \a size, which is not larger than \a rect.
gfx::Rect arrow_box(const gfx::Rect& rect, gfx::Size size,
                    ArrowDirection direction) {
  constexpr float half = 0.5F;
  // the base, which is odd, lies right of or below the middle; the tip leans to
  // where it points
  const auto start = [](float from, float room, bool leans) {
    const float middle = room * half;
    const float place = leans ? std::floor(middle) + line_width
                              : std::ceil(middle - (half / 2));
    return from + std::min(place, std::floor(room));
  };
  const float x =
      start(rect.x0, rect.width() - size.w, direction == ArrowDirection::right);
  const float y =
      start(rect.y0, rect.height() - size.h, direction == ArrowDirection::down);
  return {x, y, x + size.w, y + size.h};
}

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
}

Shades panel_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::panel_background));
}

Shades menu_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::menu_background));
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

void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders) {
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (has_area(rect)) {
    const gfx::Paint paint{.color = color};
    // the horizontal lines from side to side, the vertical ones between
    // them, so that no pixel is drawn twice
    if (borders.has(Border::top)) {
      canvas.fill_rect({rect.x0, rect.y0, rect.x1, rect.y0 + line_width},
                       paint);
    }
    if (borders.has(Border::bottom)) {
      canvas.fill_rect({rect.x0, rect.y1 - line_width, rect.x1, rect.y1},
                       paint);
    }
    if (borders.has(Border::left) && inner.y0 < inner.y1) {
      canvas.fill_rect({rect.x0, inner.y0, rect.x0 + line_width, inner.y1},
                       paint);
    }
    if (borders.has(Border::right) && inner.y0 < inner.y1) {
      canvas.fill_rect({rect.x1 - line_width, inner.y0, rect.x1, inner.y1},
                       paint);
    }
  }
  rect = inner;
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, {.color = color});
  }
}

void draw_edge(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
               Edge edge, BorderFlags borders) {
  const auto draw = [&](const gfx::Color& upper, const gfx::Color& lower) {
    draw_line_pair(canvas, rect, {.upper = upper, .lower = lower}, borders);
  };
  switch (edge) {
    case Edge::button:
      draw(shades.light, shades.line);
      draw(shades.midlight, shades.shade);
      break;
    case Edge::window:
      draw(shades.midlight, shades.line);
      draw(shades.light, shades.shade);
      break;
    case Edge::page:
      draw(shades.light, shades.line);
      draw(shades.surface, shades.shade);
      break;
    case Edge::pressed:
      draw(shades.line, shades.light);
      draw(shades.shade, shades.surface);
      break;
    case Edge::held:
      draw(shades.shade, shades.light);
      draw(shades.line, shades.surface);
      break;
    case Edge::field:
      draw(shades.shade, shades.light);
      draw(shades.line, shades.midlight);
      break;
    case Edge::thin_raised:
      draw(shades.light, shades.shade);
      break;
    case Edge::thin_sunken:
      draw(shades.shade, shades.light);
      break;
  }
}

void draw_surface(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                  Edge edge, const gfx::Color& color, BorderFlags borders) {
  fill(canvas, rect, color);
  draw_edge(canvas, rect, shades, edge, borders);
}

void draw_etched(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                 BorderFlags borders) {
  draw_edge(canvas, rect, shades, Edge::thin_sunken, borders);
  draw_edge(canvas, rect, shades, Edge::thin_raised, borders);
}

void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color) {
  // every other pixel; a view's size is not bounded, a screen's is
  constexpr float longest = 8192;
  constexpr float period = 2 * line_width;
  if (!has_area(rect) || rect.width() < period || rect.height() < period) {
    return;
  }
  // where the distances from the first dot add up to an even number, all around
  const auto after = [](float length) {
    return std::fmod(std::floor(length) - line_width, period);
  };
  const auto dots = [&](float from, float to) {
    return static_cast<std::int32_t>(
        std::ceil((std::min(to - from, longest) - (line_width / 2)) / period));
  };
  const auto across = [&](float from, float y) {
    const std::int32_t count = dots(from, rect.x1);
    for (std::int32_t i = 0; i < count; i++) {
      const float x = from + (static_cast<float>(i) * period);
      fill(canvas, {x, y, x + line_width, y + line_width}, color);
    }
  };
  const auto down = [&](float x, float from) {
    const std::int32_t count = dots(from, rect.y1 - line_width);
    for (std::int32_t i = 0; i < count; i++) {
      const float y = from + (static_cast<float>(i) * period);
      fill(canvas, {x, y, x + line_width, y + line_width}, color);
    }
  };
  // the corners belong to the lines across
  across(rect.x0, rect.y0);
  across(rect.x0 + after(rect.height()), rect.y1 - line_width);
  down(rect.x0, rect.y0 + period);
  down(rect.x1 - line_width,
       rect.y0 + (after(rect.width()) == 0 ? period : line_width));
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                float depth) {
  constexpr float deepest = 64;
  if (!has_area(rect)) {
    return;
  }
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const bool across =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  // where there is less room it is smaller
  const auto deep_enough = [](float base) {
    return std::floor((base + 1) / 2);
  };
  const float fit = std::min(
      {depth, deepest,
       upright ? deep_enough(rect.width()) : std::floor(rect.width()),
       across ? deep_enough(rect.height()) : std::floor(rect.height())});
  if (!(fit >= 1)) {
    return;
  }
  const float base = (2 * fit) - 1;
  const gfx::Rect box =
      arrow_box(rect, {upright ? base : fit, across ? base : fit}, direction);
  // one line of pixels after the other
  for (std::int32_t i = 0; i < static_cast<std::int32_t>(fit); i++) {
    fill(canvas, arrow_line(box, direction, fit, static_cast<float>(i)), color);
  }
}

void draw_control_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                        ArrowDirection direction, const gfx::Color& color,
                        const Shades& shades, bool disabled, float depth) {
  if (disabled) {
    draw_arrow(canvas,
               {rect.x0 + line_width, rect.y0 + line_width,
                rect.x1 + line_width, rect.y1 + line_width},
               direction, shades.emboss, depth);
  }
  draw_arrow(canvas, rect, direction, disabled ? shades.disabled : color,
             depth);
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

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  draw_pattern(canvas, box, check_mark, '#', color);
}

}  // namespace kde1look::details
