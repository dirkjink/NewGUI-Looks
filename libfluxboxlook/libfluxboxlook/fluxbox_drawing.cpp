// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfluxboxlook/private/fluxbox_drawing.hpp>

#include <libfluxboxlook/private/fluxbox_colors.hpp>
#include <libfluxboxlook/private/fluxbox_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <array>
#include <cmath>
#include <span>
#include <string_view>

namespace fluxboxlook::details {

using lookcommon::is_diagonal;
using lookcommon::triangle_in;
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

Accent accent_of(const Palette& palette) {
  return {.face = {.top = palette.get(ColorRole::menu_selected_background),
                   .bottom = palette.get(ColorRole::window_tab)},
          .text = palette.get(ColorRole::window_text)};
}

Ends ends_of(const Palette& palette, const gfx::Color& color) {
  const Ends active = accent_of(palette).face;
  return {.top = color,
          .bottom = color == active.top ? active.bottom : lower_end(color)};
}

Ends face_of(const Theme& theme) {
  return {.top = theme.top, .bottom = theme.bottom};
}

gfx::Color focus_color_of(const Palette& palette) {
  // the end that differs more from the window
  const Ends active = accent_of(palette).face;
  return theme_of(palette).dark ? active.top : active.bottom;
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

gfx::Paint gradient(const gfx::Rect& rect, const Ends& ends) {
  // the first row has the first color itself: half a pixel further down than
  // the canvas would have it
  constexpr float half = 0.5F;
  return {.gradient = gfx::LinearGradient{
              .p0 = {rect.x0, rect.y0 + half},
              .p1 = {rect.x0, rect.y1 + half},
              .stops = {{{.offset = 0, .color = ends.top},
                         {.offset = 1, .color = ends.bottom}}},
              .count = 2}};
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
              const Ends& face, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, theme.line, borders);
  fill(canvas, inside, gradient(inside, face));
}

void draw_pressed(gfx::Canvas& canvas, const gfx::Rect& rect) {
  // as measured
  constexpr float darker = 0.74F;
  constexpr float lighter = 1.49F;
  if (!has_area(rect)) {
    return;
  }
  const gfx::Color dark = shade(pressed_color, darker);
  const gfx::Color light = shade(pressed_color, lighter);
  fill(canvas, rect, dark);
  fill(canvas, {rect.x0 + line_width, rect.y0 + line_width, rect.x1, rect.y1},
       light);
  fill(canvas, rect.inset_by_copy(line_width, line_width), pressed_color);
}

namespace {

constexpr auto right_rows = std::to_array<std::string_view>(
    {"##....", "####..", "######", "####..", "##...."});
constexpr auto left_rows = std::to_array<std::string_view>(
    {"....##", "..####", "######", "..####", "....##"});
constexpr auto down_rows = std::to_array<std::string_view>(
    {"#####", "#####", ".###.", ".###.", "..#..", "..#.."});
constexpr auto up_rows = std::to_array<std::string_view>(
    {"..#..", "..#..", ".###.", ".###.", "#####", "#####"});
constexpr auto bullet_rows =
    std::to_array<std::string_view>({"##..", "####", "##.."});

std::span<const std::string_view> arrow_rows(ArrowDirection direction) {
  switch (direction) {
    case ArrowDirection::left:
      return left_rows;
    case ArrowDirection::right:
      return right_rows;
    case ArrowDirection::up:
      return up_rows;
    default:
      return down_rows;
  }
}

// A pattern in the middle of \a rect, scaled to whole pixels.
void draw_middle(gfx::Canvas& canvas, const gfx::Rect& rect,
                 std::span<const std::string_view> rows,
                 const gfx::Color& color, float scale) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Size size{
      std::round(static_cast<float>(rows.front().size()) * scale),
      std::round(static_cast<float>(rows.size()) * scale)};
  draw_pattern(canvas, box_in(rect, size), rows, '#', color);
}

}  // namespace

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                float scale) {
  if (!is_diagonal(direction)) {
    draw_middle(canvas, rect, arrow_rows(direction), color, scale);
    return;
  }
  constexpr float corner = 6;
  const float side = std::round(corner * scale);
  if (!has_area(rect)) {
    return;
  }
  if (const gfx::Rect box = box_in(rect, {side, side}); has_area(box)) {
    canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
  }
}

void draw_bullet(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color, float scale) {
  draw_middle(canvas, rect, bullet_rows, color, scale);
}

}  // namespace fluxboxlook::details
