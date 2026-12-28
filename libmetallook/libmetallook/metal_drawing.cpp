// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmetallook/private/metal_drawing.hpp>

#include <libmetallook/private/metal_colors.hpp>
#include <libmetallook/private/metal_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/line.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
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
#include <vector>

namespace metallook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The size of the font the sizes were measured with.
constexpr float theme_font_size = 12;

// Line \a i, from the tip on, of an arrow \a depth high whose tip is \a tip
// wide and that fills \a box. In a corner its two sides are the arrow's; there
// the lines go away from it.
gfx::Rect arrow_line(const gfx::Rect& box, ArrowDirection direction,
                     float depth, float i, float tip) {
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

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
}

Theme theme_of(const Palette& palette) {
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  const auto get = [&](ColorRole role) {
    return over(palette.get(role), panel);
  };
  return {.panel = panel,
          .text = get(ColorRole::panel_text),
          .light = get(ColorRole::shine),
          .shade = get(ColorRole::shadow),
          .line = get(ColorRole::control_border),
          .strong = get(ColorRole::menu_selected_background),
          .frame = get(ColorRole::window_border)};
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
                BorderFlags borders, float thickness) {
  const gfx::Rect inner = inset_sides(rect, thickness, borders);
  if (has_area(rect)) {
    // the horizontal lines from side to side, the vertical ones between
    // them, so that no pixel is drawn twice
    const float top = std::min(inner.y0, rect.y1);
    const float bottom = std::max(inner.y1, top);
    fill(canvas, {rect.x0, rect.y0, rect.x1, top}, color);
    fill(canvas, {rect.x0, bottom, rect.x1, rect.y1}, color);
    const float left = std::min(inner.x0, rect.x1);
    fill(canvas, {rect.x0, top, left, bottom}, color);
    fill(canvas, {std::max(inner.x1, left), top, rect.x1, bottom}, color);
  }
  rect = inner;
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, paint);
  }
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  fill(canvas, rect, gfx::Paint{.color = color});
}

Face face_of(const Theme& theme, float length) {
  // measured: 8 of 25 pixels, 4 of 16 and 3 of 13
  constexpr float part = 0.3F;
  constexpr float small = 20;
  float light_at = part;
  if (length >= 1) {
    const float place = part * length;
    light_at =
        (length < small ? std::floor(place) : std::round(place)) / length;
  }
  const gfx::Color start = face_start(theme);
  return {.start = start,
          .light = theme.light,
          .middle = start,
          .end = theme.shade,
          .light_at = light_at,
          .middle_at = 2 * light_at};
}

Face thumb_face_of(const Theme& theme) {
  constexpr float light_until = 0.5F;
  return {.start = page_color(theme),
          .light = theme.light,
          .middle = theme.light,
          .end = theme.shade,
          .middle_at = light_until};
}

gfx::Paint face_paint(const gfx::Rect& rect, const Face& face, Border side) {
  gfx::Point start{rect.x0, rect.y0};
  gfx::Point end = start;
  switch (side) {
    case Border::top:
      end.y = rect.y1;
      break;
    case Border::bottom:
      start.y = rect.y1;
      break;
    case Border::left:
      end.x = rect.x1;
      break;
    case Border::right:
      start.x = rect.x1;
      break;
  }
  return {.gradient = gfx::LinearGradient{
              .p0 = start,
              .p1 = end,
              .stops = {{{.offset = 0, .color = face.start},
                         {.offset = face.light_at, .color = face.light},
                         {.offset = face.middle_at, .color = face.middle},
                         {.offset = 1, .color = face.end}}},
              .count = 4}};
}

void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& line,
              const gfx::Color& inside, BorderFlags borders) {
  fill(canvas, rect, inside);
  draw_lines(canvas, rect, line, borders);
}

void draw_round(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& line, const gfx::Paint& inside) {
  const auto draw = [&canvas](const gfx::Rect& area, const gfx::Paint& paint) {
    if (has_area(area)) {
      const float radius = std::min(area.width(), area.height()) / 2;
      canvas.fill_rrect({.rect = area, .radii = gfx::Radii::uniform(radius)},
                        paint);
    }
  };
  draw(rect, {.color = line});
  draw(rect.inset_by_copy(line_width, line_width), inside);
}

void draw_bumps(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& light, const gfx::Color& dark) {
  // Every row has a dot at every fourth pixel, a pixel further than the row
  // above it; light and dark rows take turns.
  constexpr std::int32_t every = 4;
  constexpr float most_columns = 8192;
  constexpr float most_rows = 64;
  if (!has_area(rect)) {
    return;
  }
  // an area that is high and narrow has as many as one that is wide
  const bool wide = rect.width() >= rect.height();
  const auto columns = static_cast<std::int32_t>(
      std::min(std::floor(rect.width()), wide ? most_columns : most_rows));
  const auto rows = static_cast<std::int32_t>(
      std::min(std::floor(rect.height()), wide ? most_rows : most_columns));
  std::vector<gfx::Line> dots;
  dots.reserve(static_cast<std::size_t>(rows) *
               static_cast<std::size_t>((columns / every) + 1));
  for (std::int32_t row = 0; row < rows; row++) {
    const float y = rect.y0 + static_cast<float>(row) + (line_width / 2);
    for (std::int32_t column = row % every; column < columns; column += every) {
      const float x = rect.x0 + static_cast<float>(column);
      dots.emplace_back(gfx::Point{x, y}, gfx::Point{x + 1, y},
                        row % 2 == 0 ? light : dark);
    }
  }
  if (!dots.empty()) {
    canvas.draw_lines(dots, line_width, gfx::Paint::Cap::butt);
  }
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float depth,
                float tip) {
  constexpr float deepest = 64;
  if (!has_area(rect)) {
    return;
  }
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const bool across =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  // where there is less room it is smaller
  const auto deep_enough = [tip](float base) {
    return std::floor((base - tip) / 2) + 1;
  };
  const float fit = std::min(
      {depth, deepest,
       upright ? deep_enough(rect.width()) : std::floor(rect.width()),
       across ? deep_enough(rect.height()) : std::floor(rect.height())});
  if (!(fit >= 1)) {
    return;
  }
  const float base = (2 * fit) - 2 + tip;
  const gfx::Rect box =
      box_in(rect, {upright ? base : fit, across ? base : fit});
  // one line of pixels after the other
  for (std::int32_t i = 0; i < static_cast<std::int32_t>(fit); i++) {
    fill(canvas, arrow_line(box, direction, fit, static_cast<float>(i), tip),
         color);
  }
}

void draw_check(gfx::Canvas& canvas, const gfx::Point& origin, float unit,
                const gfx::Color& color) {
  // the short stroke, and the long one from there up to the right in steps
  constexpr auto strokes = std::to_array<gfx::Rect>({{3, 5, 5, 10},
                                                     {5, 8, 6, 9},
                                                     {5, 7, 7, 8},
                                                     {6, 6, 8, 7},
                                                     {7, 5, 9, 6},
                                                     {8, 4, 10, 5},
                                                     {9, 3, 10, 4}});
  if (!(unit > 0) || !std::isfinite(unit)) {
    return;
  }
  for (const gfx::Rect& stroke : strokes) {
    fill(canvas,
         {origin.x + (stroke.x0 * unit), origin.y + (stroke.y0 * unit),
          origin.x + (stroke.x1 * unit), origin.y + (stroke.y1 * unit)},
         color);
  }
}

}  // namespace metallook::details
