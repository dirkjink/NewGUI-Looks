// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libserenityoslook/private/serenityos_drawing.hpp>

#include <libserenityoslook/private/serenityos_colors.hpp>
#include <libserenityoslook/private/serenityos_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace serenityoslook::details {

using ngui::look::ColorRole;

namespace {

// The size of a font whose capitals are as high as those of SerenityOS's font
// "Katica 10", 8 pixels.
constexpr float theme_font_size = 11;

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

// Line \a i, from the tip on, of an arrow \a depth high with a tip \a tip wide
// that fills \a box. In a corner its two sides are the arrow's; there the lines
// go away from it.
gfx::Rect arrow_line(const gfx::Rect& box, ArrowDirection direction,
                     float depth, float tip, float i) {
  const float from = depth - 1 - i;
  const float to = depth - 1 + tip + i;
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

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

Shades panel_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::panel_background), palette.is_dark());
}

Shades button_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::control_background),
                   palette.is_dark());
}

Shades menu_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::menu_background), palette.is_dark());
}

void draw_edge(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
               Edge edge, BorderFlags borders) {
  const auto& [surface, light, dark, darkest, groove, hover, disabled, emboss] =
      shades;
  const auto draw = [&](const gfx::Color& upper, const gfx::Color& lower) {
    draw_line_pair(canvas, rect, {.upper = upper, .lower = lower}, borders);
  };
  switch (edge) {
    case Edge::button:
      draw(light, darkest);
      draw(surface, dark);
      break;
    case Edge::window:
      draw(surface, darkest);
      draw(light, dark);
      break;
    case Edge::pressed:
      draw(darkest, light);
      draw(dark, surface);
      break;
    case Edge::field:
      draw(dark, light);
      draw(darkest, surface);
      break;
    case Edge::thin_raised:
      draw(light, dark);
      break;
    case Edge::thin_sunken:
      draw(dark, light);
      break;
  }
}

void draw_surface(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                  Edge edge, const gfx::Color& color, BorderFlags borders) {
  fill(canvas, rect, color);
  // a raised edge has a line in the surface's color, which follows the mouse
  Shades own = shades;
  if (edge == Edge::button || edge == Edge::window) {
    own.surface = color;
  }
  draw_edge(canvas, rect, own, edge, borders);
}

void draw_etched(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                 BorderFlags borders) {
  draw_edge(canvas, rect, shades, Edge::thin_sunken, borders);
  draw_edge(canvas, rect, shades, Edge::thin_raised, borders);
}

void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color) {
  lookcommon::draw_dotted_sides(canvas, rect, color);
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float depth,
                ArrowTip tip) {
  constexpr float deepest = 64;
  if (!has_area(rect)) {
    return;
  }
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const bool across =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  // where there is less room it is smaller
  const float blunt = tip == ArrowTip::pair ? 2 : 1;
  const auto deep_enough = [blunt](float base) {
    return std::floor((base + 2 - blunt) / 2);
  };
  const float fit = std::min(
      {depth, deepest,
       upright ? deep_enough(rect.width()) : std::floor(rect.width()),
       across ? deep_enough(rect.height()) : std::floor(rect.height())});
  if (!(fit >= 1)) {
    return;
  }
  const float base = (2 * (fit - 1)) + blunt;
  const gfx::Rect box =
      box_in(rect, {upright ? base : fit, across ? base : fit});
  // one line of pixels after the other
  for (std::int32_t i = 0; i < static_cast<std::int32_t>(fit); i++) {
    fill(canvas, arrow_line(box, direction, fit, blunt, static_cast<float>(i)),
         color);
  }
}

void draw_control_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                        ArrowDirection direction, const gfx::Color& color,
                        const Shades& shades, bool disabled, float depth,
                        ArrowTip tip) {
  if (disabled) {
    draw_arrow(canvas,
               {rect.x0 + line_width, rect.y0 + line_width,
                rect.x1 + line_width, rect.y1 + line_width},
               direction, shades.emboss, depth, tip);
  }
  draw_arrow(canvas, rect, direction, disabled ? shades.dark : color, depth,
             tip);
}

void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect, const Shades& shades,
               std::int32_t count) {
  constexpr float period = 3;
  constexpr float side = 2 * line_width;
  if (!has_area(rect)) {
    return;
  }
  const bool upright = rect.height() > rect.width();
  const float length = upright ? rect.height() : rect.width();
  const std::int32_t most =
      std::min(count, static_cast<std::int32_t>(std::min(
                          length / period, static_cast<float>(count))));
  const float all = (static_cast<float>(most) * period) - line_width;
  const gfx::Rect row =
      box_in(rect, upright ? gfx::Size{side, all} : gfx::Size{all, side});
  for (std::int32_t i = 0; i < most; i++) {
    const float at = static_cast<float>(i) * period;
    const float x = row.x0 + (upright ? 0 : at);
    const float y = row.y0 + (upright ? at : 0);
    fill(canvas, {x, y, x + side, y + side}, shades.dark);
    fill(canvas, {x + line_width, y + line_width, x + side, y + side},
         shades.light);
  }
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  // the short stroke down and the long one up, each three pixels high
  constexpr float theme_box = 7;
  constexpr auto short_stroke =
      std::to_array<gfx::Point>({{0, 2}, {2, 4}, {2, 7}, {0, 5}});
  constexpr auto long_stroke =
      std::to_array<gfx::Point>({{2, 4}, {7, -0.5F}, {7, 2.5F}, {2, 7}});
  if (!has_area(box)) {
    return;
  }
  const float unit = std::min(box.width(), box.height()) / theme_box;
  const auto draw = [&](auto points) {
    for (gfx::Point& point : points) {
      point = {box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
    }
    canvas.fill_convex_polygon(points, {.color = color});
  };
  draw(short_stroke);
  draw(long_stroke);
}

}  // namespace serenityoslook::details
