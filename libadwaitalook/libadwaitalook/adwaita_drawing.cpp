// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libadwaitalook/private/adwaita_drawing.hpp>

#include <libadwaitalook/private/adwaita_colors.hpp>
#include <libadwaitalook/private/adwaita_control_look.hpp>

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

namespace adwaitalook::details {

namespace {

// The theme's font: 11 pt at 96 dpi
constexpr float theme_font_size = 11.0F * 96 / 72;

// The arrow icons: an angle 8 wide and 4 high in an icon of 16
constexpr float arrow_half_width = 4.0F / icon_size;
constexpr float arrow_half_height = 2.0F / icon_size;
constexpr float arrow_stroke = 2.0F / icon_size;

// The check mark in a box of 20
constexpr float check_box_size = 20;
constexpr auto check_points =
    std::to_array<gfx::Point>({{4.7F, 9.8F}, {8.6F, 13.7F}, {15.5F, 6.8F}});
constexpr float check_stroke = 2;

// An open line of opaque \a color through three points with round ends and a
// round corner, as the theme's icons have them.
void stroke_angle(gfx::Canvas& canvas, const std::array<gfx::Point, 3>& points,
                  float width, const gfx::Color& color) {
  canvas.stroke_polyline(points, false,
                         {.color = color, .stroke_width = width});
  const float radius = width / 2;
  for (const gfx::Point& point : points) {
    canvas.fill_ellipse({point.x - radius, point.y - radius, point.x + radius,
                         point.y + radius},
                        {.color = color});
  }
}

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ngui::look::ColorRole::control_highlight);
}

gfx::Color focus_color(const Palette& palette) {
  return standalone_accent(accent_of(palette), palette.is_dark())
      .with_alpha(focus_opacity);
}

gfx::RRect capsule_of(const gfx::Rect& rect) {
  const float radius =
      std::max(0.0F, std::min(rect.width(), rect.height()) / 2);
  return {.rect = rect, .radii = gfx::Radii::uniform(radius)};
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float icon) {
  const gfx::Rect box = square_in(rect, icon);
  if (!has_area(box)) {
    return;
  }
  const float x = (box.x0 + box.x1) / 2;
  const float y = (box.y0 + box.y1) / 2;
  const float wide = arrow_half_width * box.width();
  const float high = arrow_half_height * box.width();
  std::array<gfx::Point, 3> points{};
  switch (direction) {
    case ArrowDirection::left:
      points = {{{x + high, y - wide}, {x - high, y}, {x + high, y + wide}}};
      break;
    case ArrowDirection::right:
      points = {{{x - high, y - wide}, {x + high, y}, {x - high, y + wide}}};
      break;
    case ArrowDirection::up:
      points = {{{x - wide, y + high}, {x, y - high}, {x + wide, y + high}}};
      break;
    case ArrowDirection::down:
      points = {{{x - wide, y - high}, {x, y + high}, {x + wide, y - high}}};
      break;
    case ArrowDirection::left_up:
      points = {
          {{x - high, y + high}, {x - high, y - high}, {x + high, y - high}}};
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
          {{x + high, y + high}, {x - high, y + high}, {x - high, y - high}}};
      break;
  }
  stroke_angle(canvas, points, arrow_stroke * box.width(), color);
}

void draw_check_mark(gfx::Canvas& canvas, const gfx::Rect& box,
                     const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  const float unit = box.width() / check_box_size;
  std::array<gfx::Point, check_points.size()> points{};
  std::ranges::transform(
      check_points, points.begin(), [&](const gfx::Point& point) {
        return gfx::Point{box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
      });
  stroke_angle(canvas, points, check_stroke * unit, color);
}

}  // namespace adwaitalook::details
