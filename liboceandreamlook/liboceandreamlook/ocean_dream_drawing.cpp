// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboceandreamlook/private/ocean_dream_drawing.hpp>

#include <liboceandreamlook/private/ocean_dream_colors.hpp>
#include <liboceandreamlook/private/ocean_dream_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <array>
#include <cmath>
#include <span>
#include <string_view>

namespace oceandreamlook::details {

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

namespace {

constexpr auto tick_rows = std::to_array<std::string_view>(
    {"......#.", "......#5", ".....##.", "....##..", "55.5#...", "##5#5...",
     ".5##....", "...#...."});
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
  const gfx::Rect place = pattern_in(rect, rows, scale);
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
  const gfx::Rect place = pattern_in(rect, rows, scale);
  draw_pattern(canvas, place, rows, 'o', inside);
  draw_pattern(canvas, place, rows, '#', line);
}

}  // namespace oceandreamlook::details
