// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenboxlook/private/openbox_drawing.hpp>

#include <libopenboxlook/private/openbox_colors.hpp>
#include <libopenboxlook/private/openbox_control_look.hpp>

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

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <string_view>

namespace openboxlook::details {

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
  const gfx::Color top = palette.get(ColorRole::status_bar);
  const gfx::Color bottom = palette.get(ColorRole::window_tab);
  // the blue of the theme has its measured companions, another accent such as
  // are as far from it
  constexpr float lighter_end = 0.95F;
  constexpr float darker = 0.78F;
  const bool own = top == hex(0x6375CE);
  return {.face = {.top = top, .bottom = bottom},
          .chosen = {.top = bottom,
                     .bottom = own ? hex(0x5A71C5) : shade(top, lighter_end)},
          .pressed = own ? hex(0x4C59A6) : shade(top, darker),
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

Ends handle_of(const Theme& theme) {
  return {.top = theme.panel, .bottom = theme.slot};
}

gfx::Color focus_color_of(const Palette& palette) {
  // what differs enough from the window
  constexpr float lighter = 0.35F;
  const Ends active = accent_of(palette).face;
  return theme_of(palette).dark ? mix(active.top, hex(0xFFFFFF), lighter)
                                : active.bottom;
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

namespace {

// The upper right pixel of a surface with an edge, as measured: that of a menu
// belongs to its right side, that of a pressed button to its upper one.
enum class Corner : std::uint8_t { of_right, of_top };

// One color with an edge above and at the left and one on the other sides.
void draw_beveled(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color, const gfx::Color& before,
                  const gfx::Color& after, Corner corner) {
  if (!has_area(rect)) {
    return;
  }
  fill(canvas, rect, before);
  fill(canvas, {rect.x0 + line_width, rect.y0 + line_width, rect.x1, rect.y1},
       after);
  if (corner == Corner::of_right) {
    fill(canvas,
         {std::max(rect.x0, rect.x1 - line_width), rect.y0, rect.x1,
          std::min(rect.y1, rect.y0 + line_width)},
         after);
  }
  fill(canvas, rect.inset_by_copy(line_width, line_width), color);
}

}  // namespace

void draw_raised(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                 BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, theme.line, borders);
  draw_beveled(canvas, inside, theme.panel, theme.high, theme.low,
               Corner::of_right);
}

void draw_pressed(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color) {
  // as measured
  constexpr float darker = 0.75F;
  constexpr float lighter = 1.5F;
  draw_beveled(canvas, rect, color, shade(color, darker), shade(color, lighter),
               Corner::of_top);
}

namespace {

constexpr auto right_rows = std::to_array<std::string_view>(
    {"#...", "##..", "###.", "####", "###.", "##..", "#..."});
constexpr auto left_rows = std::to_array<std::string_view>(
    {"...#", "..##", ".###", "####", ".###", "..##", "...#"});
constexpr auto down_rows = std::to_array<std::string_view>(
    {"#######", ".#####.", "..###..", "...#..."});
constexpr auto up_rows = std::to_array<std::string_view>(
    {"...#...", "..###..", ".#####.", "#######"});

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
  const gfx::Size size = size_of(rows);
  draw_pattern(
      canvas,
      box_in(rect, {std::round(size.w * scale), std::round(size.h * scale)}),
      rows, '#', color);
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

gfx::Size size_of(std::span<const std::string_view> rows) {
  return rows.empty() ? gfx::Size{}
                      : gfx::Size{static_cast<float>(rows.front().size()),
                                  static_cast<float>(rows.size())};
}

}  // namespace openboxlook::details
