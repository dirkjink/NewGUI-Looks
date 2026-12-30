// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libukuilook/private/ukui_drawing.hpp>

#include <libukuilook/private/ukui_colors.hpp>
#include <libukuilook/private/ukui_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace ukuilook::details {

namespace {

// The font measured with: 10 pt at 96 dpi
constexpr float theme_font_size = 10.0F * 96 / 72;

// The middle of the check mark's line in a box of mark_size
constexpr auto check_points =
    std::to_array<gfx::Point>({{3, 8}, {6.4F, 11.4F}, {13, 4}});
constexpr float check_stroke = 1.2F;

// The height of an arrow for half its width, and its line
constexpr float arrow_height = 0.5F;
constexpr float arrow_stroke = 1.3F;

// What a disabled accent keeps of its color, and the white on it
constexpr float disabled_accent = 0.45F;
constexpr float disabled_sign_light = 0.73F;
constexpr float disabled_sign_dark = 0.3F;
// the dark variant's white is not quite one
constexpr float sign_dark = 0.9F;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ngui::look::ColorRole::status_bar);
}

gfx::Color faded(const Palette& palette, const gfx::Color& color) {
  return over(color.with_alpha(disabled_accent),
              palette.get(ngui::look::ColorRole::panel_background));
}

gfx::Color sign_on(const Palette& palette, const gfx::Color& surface,
                   bool disabled) {
  const bool dark = palette.is_dark();
  float opacity = dark ? sign_dark : 1;
  if (disabled) {
    opacity = dark ? disabled_sign_dark : disabled_sign_light;
  }
  return over(text_on(accent_of(palette)).with_alpha(opacity), surface);
}

gfx::RRect capsule_of(const gfx::Rect& rect) {
  const float radius =
      std::max(0.0F, std::min(rect.width(), rect.height()) / 2);
  return {.rect = rect, .radii = gfx::Radii::uniform(radius)};
}

void draw_face(gfx::Canvas& canvas, const gfx::RRect& shape,
               const gfx::Color& color) {
  if (has_area(shape.rect)) {
    canvas.fill_rrect(shape, {.color = color});
  }
}

void draw_focused(gfx::Canvas& canvas, const gfx::RRect& shape,
                  const gfx::Color& ring,
                  const std::optional<gfx::Color>& face) {
  if (!has_area(shape.rect)) {
    return;
  }
  const gfx::RRect inner{
      .rect = shape.rect.inset_by_copy(focus_inset, focus_inset),
      .radii = inner_radii(shape.radii, focus_inset)};
  if (!has_area(inner.rect)) {
    draw_face(canvas, shape, ring);
    return;
  }
  canvas.fill_ring(shape, inner, {.color = ring});
  if (face.has_value()) {
    draw_face(canvas, inner, *face);
  }
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half) {
  const gfx::Rect box = square_in(rect, 2 * half);
  if (!has_area(box)) {
    return;
  }
  const float x = (box.x0 + box.x1) / 2;
  const float y = (box.y0 + box.y1) / 2;
  const float wide = std::max(0.0F, (box.width() - arrow_stroke) / 2);
  const float high = wide * arrow_height;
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
  canvas.stroke_polyline(points, false,
                         {.color = color,
                          .stroke_width = arrow_stroke,
                          .cap = gfx::Paint::Cap::round,
                          .join = gfx::Paint::Join::round});
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  const float unit = box.width() / mark_size;
  if (!has_area(box) || !(unit > 0)) {
    return;
  }
  std::array<gfx::Point, check_points.size()> points{};
  std::ranges::transform(
      check_points, points.begin(), [&](const gfx::Point& point) {
        return gfx::Point{box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
      });
  canvas.stroke_polyline(points, false,
                         {.color = color,
                          .stroke_width = check_stroke * unit,
                          .cap = gfx::Paint::Cap::round,
                          .join = gfx::Paint::Join::round});
}

}  // namespace ukuilook::details
