// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnextsteplook/private/nextstep_drawing.hpp>

#include <libnextsteplook/private/nextstep_colors.hpp>
#include <libnextsteplook/private/nextstep_control_look.hpp>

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

namespace nextsteplook::details {

using lookcommon::Triangle;
using lookcommon::triangle_in;
using ngui::look::ColorRole;

namespace {

// The font size at which NeXTSTEP was measured: 10 pt at 96 dpi.
constexpr float theme_font_size = 40.0F / 3;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

Shades panel_shades(const Palette& palette) {
  return shades_of(palette.get(ColorRole::panel_background));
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

void draw_control_edge(gfx::Canvas& canvas, gfx::Rect& rect, Relief relief,
                       const gfx::Color& deep, const gfx::Color& outer,
                       BorderFlags borders) {
  constexpr BorderFlags first = BorderFlags(Border::top) | Border::left;
  constexpr BorderFlags second = BorderFlags(Border::bottom) | Border::right;
  const bool raised = relief == Relief::raised;
  // the outer line below and at the right has the corners, inside it is the
  // other one
  gfx::Rect inner = rect;
  draw_lines(canvas, inner, raised ? black : white, borders & second);
  if (raised) {
    draw_edge(canvas, inner, shades_of(light_gray), relief, borders);
  } else {
    draw_lines(canvas, inner, outer, borders & first);
    draw_edge(canvas, inner, {.light = light_gray, .dark = deep}, relief,
              borders);
  }
  rect = inset_sides(rect, control_inset, borders);
}

void draw_control(gfx::Canvas& canvas, gfx::Rect& rect, Relief relief,
                  const gfx::Color& color, BorderFlags borders) {
  fill(canvas, rect, color);
  draw_control_edge(canvas, rect, relief, black, dark_gray, borders);
}

void draw_etched(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                 BorderFlags borders) {
  draw_edge(canvas, rect, shades, Relief::sunken, borders);
  draw_edge(canvas, rect, shades, Relief::raised, borders);
}

void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color) {
  // every other pixel; a view's size is not bounded, a screen's is
  constexpr float longest = 8192;
  constexpr float period = 2;
  if (!has_area(rect) || rect.width() < period || rect.height() < period) {
    return;
  }
  const gfx::Paint paint{.color = color};
  const float right = std::min(rect.x1, rect.x0 + longest);
  const float bottom = std::min(rect.y1, rect.y0 + longest);
  for (const float y : {rect.y0, rect.y1 - line_width}) {
    for (float x = rect.x0; x + line_width <= right; x += period) {
      canvas.fill_rect({x, y, x + line_width, y + line_width}, paint);
    }
  }
  for (const float x : {rect.x0, rect.x1 - line_width}) {
    for (float y = rect.y0 + period; y + line_width < bottom; y += period) {
      canvas.fill_rect({x, y, x + line_width, y + line_width}, paint);
    }
  }
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side) {
  if (const gfx::Rect box = box_in(rect, {side, side}); has_area(box)) {
    canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
  }
}

void draw_edged_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                      ArrowDirection direction, const Shades& shades,
                      float side) {
  const gfx::Rect box = box_in(rect, {side, side});
  // the lines run through the middle of their pixels
  constexpr float half = line_width / 2;
  if (!has_area(box) || !has_area(box.inset_by_copy(half, half))) {
    return;
  }
  const Triangle points = triangle_in(box.inset_by_copy(half, half), direction);
  const gfx::Point middle{(points[0].x + points[1].x + points[2].x) / 3,
                          (points[0].y + points[1].y + points[2].y) / 3};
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
                           {.color = lit ? shades.dark : shades.light,
                            .stroke_width = line_width,
                            .cap = gfx::Paint::Cap::square});
  }
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color, const gfx::Color* light) {
  // NeXTSTEP's box with its edge: a short stroke down, a long one up
  constexpr float theme_box = 15;
  constexpr float stroke = 1.7F;
  if (!has_area(box)) {
    return;
  }
  const float unit = std::min(box.width(), box.height()) / theme_box;
  const auto draw = [&](float left, const gfx::Color& with) {
    const float x = box.x0 - (left * unit);
    const auto points = std::to_array<gfx::Point>(
        {{x + (4.7F * unit), box.y0 + (5 * unit)},
         {x + (4.7F * unit), box.y0 + (10.3F * unit)},
         {x + (11.3F * unit), box.y0 + (3.2F * unit)}});
    canvas.stroke_polyline(points, false,
                           {.color = with, .stroke_width = stroke * unit});
  };
  if (light != nullptr) {
    draw(line_width, *light);
  }
  draw(0, color);
}

}  // namespace nextsteplook::details
