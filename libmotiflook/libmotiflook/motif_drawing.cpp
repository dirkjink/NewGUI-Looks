// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmotiflook/private/motif_drawing.hpp>

#include <libmotiflook/private/motif_colors.hpp>
#include <libmotiflook/private/motif_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace motiflook::details {

using lookcommon::Triangle;
using lookcommon::triangle_in;
using ngui::look::ColorRole;

namespace {

// The font size at which Motif was measured: 10 pt at 96 dpi.
constexpr float theme_font_size = 40.0F / 3;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ColorRole::keyboard_navigation);
}

Shades panel_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::panel_background));
}

Shades menu_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::menu_background));
}

Shades field_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::document_background));
}

void draw_edge(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
               Relief relief, BorderFlags borders) {
  const bool raised = relief == Relief::raised;
  // the lines above and at the left have the corners they share with the others
  constexpr BorderFlags first = BorderFlags(Border::top) | Border::left;
  constexpr BorderFlags second = BorderFlags(Border::bottom) | Border::right;
  gfx::Rect lower = inset_sides(rect, line_width, borders & first);
  draw_lines(canvas, lower, raised ? shades.dark : shades.light,
             borders & second);
  gfx::Rect upper = rect;
  draw_lines(canvas, upper, raised ? shades.light : shades.dark,
             borders & first);
  rect = inset_sides(rect, line_width, borders);
}

void draw_surface(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                  Relief relief, const gfx::Color& color, BorderFlags borders) {
  fill(canvas, rect, color);
  draw_edge(canvas, rect, shades, relief, borders);
}

void draw_etched(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                 BorderFlags borders) {
  draw_edge(canvas, rect, shades, Relief::sunken, borders);
  draw_edge(canvas, rect, shades, Relief::raised, borders);
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side) {
  if (const gfx::Rect box = box_in(rect, {side, side}); has_area(box)) {
    canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
  }
}

void draw_edged_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                      ArrowDirection direction, const Shades& shades,
                      Relief relief, float side) {
  const gfx::Rect box = box_in(rect, {side, side});
  // the lines run through the middle of their pixels
  constexpr float half = line_width / 2;
  if (!has_area(box) || !has_area(box.inset_by_copy(half, half))) {
    return;
  }
  const Triangle points = triangle_in(box.inset_by_copy(half, half), direction);
  const gfx::Point middle{(points[0].x + points[1].x + points[2].x) / 3,
                          (points[0].y + points[1].y + points[2].y) / 3};
  const bool raised = relief == Relief::raised;
  for (std::size_t i = 0; i < points.size(); i++) {
    const gfx::Point& from = points.at(i);
    const gfx::Point& to = points.at((i + 1) % points.size());
    // light falls from the left and from above, on lines that go down less from
    // the left
    const float x = ((from.x + to.x) / 2) - middle.x;
    const float y = ((from.y + to.y) / 2) - middle.y;
    const bool lit = x + y < 0;
    const auto line = std::to_array<gfx::Point>({from, to});
    canvas.stroke_polyline(line, false,
                           {.color = lit == raised ? shades.light : shades.dark,
                            .stroke_width = line_width,
                            .cap = gfx::Paint::Cap::square});
  }
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  // Motif's box with its edge; the short stroke and the long one, which overlap
  constexpr float theme_box = 16;
  constexpr auto short_stroke = std::to_array<gfx::Point>(
      {{1, 7.5F}, {3.5F, 5.5F}, {7.5F, 9}, {7.5F, 15}});
  constexpr auto long_stroke =
      std::to_array<gfx::Point>({{5.5F, 10.5F}, {15, 1}, {15, 3}, {7.5F, 15}});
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

}  // namespace motiflook::details
