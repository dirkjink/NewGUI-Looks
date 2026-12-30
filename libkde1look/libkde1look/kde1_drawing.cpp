// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde1look/private/kde1_drawing.hpp>

#include <libkde1look/private/kde1_colors.hpp>
#include <libkde1look/private/kde1_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <string_view>

namespace kde1look::details {

using ngui::look::ColorRole;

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

Shades panel_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::panel_background));
}

Shades menu_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::menu_background));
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

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  draw_pattern(canvas, box, check_mark, '#', color);
}

}  // namespace kde1look::details
