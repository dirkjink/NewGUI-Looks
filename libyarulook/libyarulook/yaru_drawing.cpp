// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libyarulook/private/yaru_drawing.hpp>

#include <libyarulook/private/yaru_colors.hpp>
#include <libyarulook/private/yaru_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace yarulook::details {

namespace {

// The theme's font: 11 pt at 96 dpi
constexpr float theme_font_size = 11.0F * 96 / 72;

// The arrow icons: a triangle 12 wide and 6 high in an icon of 16
constexpr float triangle_half_width = 6.0F / icon_size;
constexpr float triangle_half_height = 3.0F / icon_size;

// The check mark in a box of 16
constexpr auto check_points =
    std::to_array<gfx::Point>({{3.6F, 7.4F}, {6.9F, 10.7F}, {12.4F, 5.2F}});
constexpr float check_stroke = 1.8F;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ngui::look::ColorRole::control_highlight);
}

gfx::Color focus_color(const Palette& palette) {
  return focus_tone.of(accent_of(palette), palette.is_dark())
      .with_alpha(focus_opacity);
}

gfx::RRect capsule_of(const gfx::Rect& rect) {
  const float radius =
      std::max(0.0F, std::min(rect.width(), rect.height()) / 2);
  return {.rect = rect, .radii = gfx::Radii::uniform(radius)};
}

void draw_triangle(gfx::Canvas& canvas, const gfx::Rect& rect,
                   ArrowDirection direction, const gfx::Color& color,
                   float icon) {
  const gfx::Rect box = square_in(rect, icon);
  if (!has_area(box)) {
    return;
  }
  const float x = (box.x0 + box.x1) / 2;
  const float y = (box.y0 + box.y1) / 2;
  const float wide = triangle_half_width * box.width();
  const float high = triangle_half_height * box.width();
  std::array<gfx::Point, 3> points{};
  switch (direction) {
    case ArrowDirection::left:
      points = {{{x + high, y - wide}, {x + high, y + wide}, {x - high, y}}};
      break;
    case ArrowDirection::right:
      points = {{{x - high, y - wide}, {x + high, y}, {x - high, y + wide}}};
      break;
    case ArrowDirection::up:
      points = {{{x - wide, y + high}, {x, y - high}, {x + wide, y + high}}};
      break;
    case ArrowDirection::down:
      points = {{{x - wide, y - high}, {x + wide, y - high}, {x, y + high}}};
      break;
    case ArrowDirection::left_up:
      points = {
          {{x - high, y - high}, {x + high, y - high}, {x - high, y + high}}};
      break;
    case ArrowDirection::right_up:
      points = {
          {{x - high, y - high}, {x + high, y - high}, {x + high, y + high}}};
      break;
    case ArrowDirection::right_down:
      points = {
          {{x + high, y - high}, {x + high, y + high}, {x - high, y + high}}};
      break;
    case ArrowDirection::left_down:
      points = {
          {{x - high, y - high}, {x + high, y + high}, {x - high, y + high}}};
      break;
  }
  canvas.fill_convex_polygon(points, {.color = color});
}

void draw_check_mark(gfx::Canvas& canvas, const gfx::Rect& box,
                     const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  const float unit = box.width() / icon_size;
  std::array<gfx::Point, check_points.size()> points{};
  std::ranges::transform(
      check_points, points.begin(), [&](const gfx::Point& point) {
        return gfx::Point{box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
      });
  canvas.stroke_polyline(points, false,
                         {.color = color, .stroke_width = check_stroke * unit});
}

}  // namespace yarulook::details
