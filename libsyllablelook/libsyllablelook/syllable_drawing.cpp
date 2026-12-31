// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsyllablelook/private/syllable_drawing.hpp>

#include <libsyllablelook/private/syllable_colors.hpp>
#include <libsyllablelook/private/syllable_control_look.hpp>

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

namespace syllablelook::details {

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
  return make_theme(palette.get(ColorRole::panel_background));
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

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

void draw_edges(gfx::Canvas& canvas, gfx::Rect& rect, const Face& face,
                BorderFlags borders) {
  draw_halves(canvas, rect, face.outer_first, face.outer_last, borders);
  // of the inner line, the first half has both corners
  constexpr BorderFlags before = BorderFlags(Border::left) | Border::top;
  constexpr BorderFlags after = BorderFlags(Border::right) | Border::bottom;
  gfx::Rect edge = rect;
  draw_lines(canvas, edge, face.inner_last, borders & after);
  edge = rect;
  draw_lines(canvas, edge, face.inner_first, borders & before);
  rect = inset_sides(rect, line_width, borders);
}

void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
               BorderFlags borders) {
  if (has_area(rect)) {
    gfx::Rect inside = rect;
    draw_edges(canvas, inside, face, borders);
    fill(canvas, inside, face.inside);
  }
}

void draw_plate(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                const gfx::Color& inside, bool held) {
  if (has_area(rect)) {
    gfx::Rect rest = rect;
    draw_halves(canvas, rest, held ? theme.shadow : theme.light,
                held ? theme.light : theme.shadow);
    fill(canvas, rest, inside);
  }
}

void draw_groove(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                 BorderFlags borders) {
  draw_halves(canvas, rect, theme.shadow, theme.light, borders);
  draw_halves(canvas, rect, theme.light, theme.shadow, borders);
}

void draw_focus(gfx::Canvas& canvas, gfx::Rect& rect, BorderFlags borders) {
  draw_lines(canvas, rect, focus_green, borders);
}

namespace {

constexpr auto tick_rows =
    std::to_array<std::string_view>({"......#", ".....##", "#...###", "##.###.",
                                     "#####..", ".###...", "..#...."});
constexpr auto cross_rows = std::to_array<std::string_view>(
    {"##.....##", ".##...##.", "..##.##..", "...###...", "...###...",
     "..##.##..", ".##...##.", "##.....##"});
constexpr auto small_cross_rows = std::to_array<std::string_view>(
    {"##...##", ".##.##.", "..###..", "..###..", ".##.##.", "##...##"});
constexpr auto open_rows = std::to_array<std::string_view>(
    {".###########.", "#...........#", "#...........#", "#...........#",
     "#...........#", "#...........#", "#.#########.#", "#...........#",
     "#...........#", "#...........#", "#...........#", "#...........#",
     ".###########."});
constexpr auto closed_rows = std::to_array<std::string_view>(
    {".###########.", "#...........#", "#.....#.....#", "#.....#.....#",
     "#.....#.....#", "#.....#.....#", "#.#########.#", "#.....#.....#",
     "#.....#.....#", "#.....#.....#", "#.....#.....#", "#...........#",
     ".###########."});

}  // namespace

namespace {}  // namespace

void draw_sign(gfx::Canvas& canvas, const gfx::Rect& rect,
               std::span<const std::string_view> rows, const gfx::Color& color,
               float scale) {
  draw_pattern(canvas, pattern_in(rect, rows, scale), rows, '#', color);
}

void draw_button_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                       ArrowDirection direction, const Theme& theme,
                       bool disabled, float scale, int rows) {
  if (!disabled || theme.dark) {
    draw_scaled_arrow(canvas, rect, direction,
                      disabled ? theme.gray_arrow : theme.ink, scale, rows);
    return;
  }
  // as measured, the light copy is to the right of where the arrow usually is,
  // and the gray one above that place
  draw_scaled_arrow(canvas, rect.offset_by_copy(line_width, 0), direction,
                    theme.light, scale, rows);
  draw_scaled_arrow(canvas, rect.offset_by_copy(0, -line_width), direction,
                    theme.gray_arrow, scale, rows);
}

void draw_grips(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                bool upright) {
  // each is a dark line and a light one
  constexpr int count = 3;
  constexpr float step = 5;
  constexpr float length = 6;
  constexpr float thick = 2 * line_width;
  constexpr float all = (step * (count - 1)) + thick;
  const gfx::Size size =
      upright ? gfx::Size{length, all} : gfx::Size{all, length};
  // and there is some of the handle around them
  constexpr float room = 4;
  if (!has_area(rect) || rect.width() < size.w + room ||
      rect.height() < size.h + room) {
    return;
  }
  const gfx::Rect place = box_in(rect, size);
  for (int i = 0; i < count; i++) {
    const float along = static_cast<float>(i) * step;
    if (upright) {
      const float y = place.y0 + along;
      fill(canvas, {place.x0, y, place.x1, y + line_width}, theme.shadow);
      fill(canvas, {place.x0, y + line_width, place.x1, y + thick},
           theme.light);
    } else {
      const float x = place.x0 + along;
      fill(canvas, {x, place.y0, x + line_width, place.y1}, theme.shadow);
      fill(canvas, {x + line_width, place.y0, x + thick, place.y1},
           theme.light);
    }
  }
}

void draw_cross(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                bool disabled, bool small, float scale) {
  if (!has_area(rect)) {
    return;
  }
  const std::span<const std::string_view> rows =
      small ? std::span<const std::string_view>(small_cross_rows)
            : std::span<const std::string_view>(cross_rows);
  // to the right of the middle where that is no whole pixel
  gfx::Rect place = pattern_in(rect, rows, scale);
  place.offset_by(rect.x1 - place.x1 > place.x0 - rect.x0 ? line_width : 0, 0);
  if (disabled && !theme.dark) {
    // as measured, the light copy has the usual place, and the gray one moves
    draw_pattern(canvas, place, rows, '#', theme.light);
    place.offset_by(-line_width, -line_width);
  }
  draw_pattern(canvas, place, rows, '#', disabled ? theme.gray : theme.ink);
}

void draw_tick(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_sign(canvas, rect, tick_rows, color, scale);
  }
}

void draw_latch(gfx::Canvas& canvas, const gfx::Rect& rect, bool expanded,
                const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_sign(canvas, rect,
              expanded ? std::span<const std::string_view>(open_rows)
                       : std::span<const std::string_view>(closed_rows),
              color, scale);
  }
}

}  // namespace syllablelook::details
