// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowsclassiclook/private/windows_classic_drawing.hpp>

#include <libwindowsclassiclook/private/windows_classic_colors.hpp>
#include <libwindowsclassiclook/private/windows_classic_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace windowsclassiclook::details {

using ngui::look::ColorRole;

namespace {

// The font size at which Windows was measured: 8 pt at 96 dpi.
constexpr float theme_font_size = 32.0F / 3;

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
  const auto& [surface, light, dark, darkest, groove, disabled, emboss] =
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
  draw_edge(canvas, rect, shades, edge, borders);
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

void draw_control_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                        ArrowDirection direction, const gfx::Color& color,
                        const Shades& shades, bool disabled, float depth) {
  if (disabled) {
    draw_tipped_arrow(canvas,
                      {rect.x0 + line_width, rect.y0 + line_width,
                       rect.x1 + line_width, rect.y1 + line_width},
                      direction, shades.emboss, depth);
  }
  draw_tipped_arrow(canvas, rect, direction, disabled ? shades.disabled : color,
                    depth);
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

}  // namespace windowsclassiclook::details
