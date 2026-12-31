// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgliderlook/private/glider_drawing.hpp>

#include <libgliderlook/private/glider_colors.hpp>
#include <libgliderlook/private/glider_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <array>
#include <cmath>
#include <span>
#include <string_view>

namespace gliderlook::details {

using lookcommon::pattern_in;
using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The font size the lengths of the look are for.
constexpr float base_font_size = 12;

}  // namespace

float scale_of(const text::TextSystem& text) {
  return text.font_size(text::FontRole::plain) / base_font_size;
}

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * scale_of(text));
}

Theme theme_of(const Palette& palette) {
  return make_theme(palette.get(ColorRole::panel_background),
                    palette.get(ColorRole::status_bar));
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

namespace {

// The two halves of a line around \a rect, which on return is the area inside
// it. The last half has both of the corners where they meet.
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

}  // namespace

void draw_edges(gfx::Canvas& canvas, gfx::Rect& rect, const Face& face,
                BorderFlags borders) {
  draw_halves(canvas, rect, face.line, face.sunken ? face.light : face.dark,
              borders);
  draw_halves(canvas, rect, face.sunken ? face.dark : face.light, face.line,
              borders);
}

void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
               BorderFlags borders, bool across) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect inside = rect;
  draw_edges(canvas, inside, face, borders);
  if (!has_area(inside)) {
    return;
  }
  if (face.upper == face.lower) {
    fill(canvas, inside, face.upper);
    return;
  }
  // as measured, the colors run from one inner line to the other
  const gfx::Rect run = rect.inset_by_copy(line_width, line_width);
  canvas.fill_rect(inside, {.gradient = gfx::LinearGradient{
                                .p0 = {run.x0, run.y0},
                                .p1 = across ? gfx::Point{run.x1, run.y0}
                                             : gfx::Point{run.x0, run.y1},
                                .stops = {{{.offset = 0, .color = face.upper},
                                           {.offset = 1, .color = face.lower}}},
                                .count = 2}});
}

void draw_groove(gfx::Canvas& canvas, gfx::Rect& rect, const Face& face,
                 BorderFlags borders) {
  draw_halves(canvas, rect, face.dark, face.light, borders);
  draw_halves(canvas, rect, face.light, face.dark, borders);
}

void draw_focus(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                BorderFlags borders) {
  draw_lines(canvas, rect, theme.accent, borders);
}

namespace {

constexpr auto tick_rows = std::to_array<std::string_view>(
    {".......#", "......##", ".....###", "#...###.", "##.###..", "#####...",
     ".###....", "..#....."});
constexpr auto grip_rows =
    std::to_array<std::string_view>({"ddl", "d.w", "lww"});
constexpr auto corner_rows = std::to_array<std::string_view>(
    {"bbbbbbbbb", "baaaaaaaw", "baaaaaaw.", "baaaaaw..", "baaaaw...",
     "baaaw....", "baaw.....", "baw......", "bw......."});
constexpr auto open_rows = std::to_array<std::string_view>(
    {"#########", ".#ooooo#.", "..#ooo#..", "...#o#...", "....#...."});
constexpr auto closed_rows = std::to_array<std::string_view>(
    {"#....", "##...", "#o#..", "#oo#.", "#ooo#", "#oo#.", "#o#..", "##...",
     "#...."});

}  // namespace

namespace {}  // namespace

void draw_sign(gfx::Canvas& canvas, const gfx::Rect& rect,
               std::span<const std::string_view> rows, const gfx::Color& color,
               float scale) {
  draw_pattern(canvas, pattern_in(rect, rows, scale), rows, '#', color);
}

void draw_grips(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
                bool upright) {
  constexpr int count = 3;
  constexpr float step = 5;
  constexpr float size = 3;
  constexpr gfx::Size level{(step * (count - 1)) + size, size};
  const gfx::Size all = upright ? gfx::Size{level.h, level.w} : level;
  if (!has_area(rect) || rect.width() < all.w || rect.height() < all.h) {
    return;
  }
  const gfx::Rect place = box_in(rect, all);
  for (int i = 0; i < count; i++) {
    const float along = static_cast<float>(i) * step;
    const float x = place.x0 + (upright ? 0 : along);
    const float y = place.y0 + (upright ? along : 0);
    const gfx::Rect grip{x, y, x + size, y + size};
    draw_pattern(canvas, grip, grip_rows, 'd', face.dark);
    draw_pattern(canvas, grip, grip_rows, 'l', face.line);
    draw_pattern(canvas, grip, grip_rows, 'w', face.light);
  }
}

void draw_default_corner(gfx::Canvas& canvas, const gfx::Rect& rect,
                         const Theme& theme, float scale) {
  constexpr float darker = 0.7F;
  constexpr float lighter = 1.3F;
  constexpr float cells = 9;
  const float side = std::round(cells * scale);
  if (!has_area(rect) || rect.width() < side || rect.height() < side) {
    return;
  }
  const gfx::Rect corner{rect.x0, rect.y0, rect.x0 + side, rect.y0 + side};
  draw_pattern(canvas, corner, corner_rows, 'b', shade(theme.paper, darker));
  draw_pattern(canvas, corner, corner_rows, 'a', theme.accent);
  draw_pattern(canvas, corner, corner_rows, 'w', shade(theme.paper, lighter));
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
  const gfx::Rect place = pattern_in(rect, rows, scale);
  draw_pattern(canvas, place, rows, 'o', inside);
  draw_pattern(canvas, place, rows, '#', line);
}

}  // namespace gliderlook::details
