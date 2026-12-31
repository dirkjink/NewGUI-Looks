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

namespace {

// The size of the font the sizes were measured with.
constexpr float theme_font_size = 12;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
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
