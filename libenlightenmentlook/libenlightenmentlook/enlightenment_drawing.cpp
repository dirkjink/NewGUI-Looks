// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenmentlook/private/enlightenment_drawing.hpp>

#include <libenlightenmentlook/private/enlightenment_colors.hpp>
#include <libenlightenmentlook/private/enlightenment_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace enlightenmentlook::details {

using ngui::look::ControlState;

namespace {

// The font measured with: 10 pt at 96 dpi
constexpr float theme_font_size = 10.0F * 96 / 72;

// The middle of the check mark's line in a box of mark_size
constexpr auto check_points =
    std::to_array<gfx::Point>({{3.1F, 6.5F}, {5.4F, 8.9F}, {10, 4.3F}});
constexpr float check_stroke = 2;

// The height of an arrow for half its width, and its line
constexpr float arrow_height = 0.5F;
constexpr float arrow_stroke = 1.6F;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ngui::look::ColorRole::status_bar);
}

gfx::Rect band_of(const gfx::Rect& rect, float thickness,
                  layout::Orientation orientation) {
  // on whole pixels: half a pixel would blur both of its edges
  const auto start = [](float from, float to, float thick) {
    return std::max(from, std::floor((from + to - thick) / 2));
  };
  if (orientation == layout::Orientation::horizontal) {
    const float thick = std::min(thickness, rect.height());
    const float y = start(rect.y0, rect.y1, thick);
    return {rect.x0, y, rect.x1, y + thick};
  }
  const float thick = std::min(thickness, rect.width());
  const float x = start(rect.x0, rect.x1, thick);
  return {x, rect.y0, x + thick, rect.y1};
}

gfx::Rect square_in(const gfx::Rect& rect, float side) {
  const float half =
      std::max(0.0F, std::min({side, rect.width(), rect.height()})) / 2;
  const float x = (rect.x0 + rect.x1) / 2;
  const float y = (rect.y0 + rect.y1) / 2;
  return {x - half, y - half, x + half, y + half};
}

gfx::Rect inset_sides(const gfx::Rect& rect, float by, BorderFlags borders) {
  return {rect.x0 + (borders.has(Border::left) ? by : 0),
          rect.y0 + (borders.has(Border::top) ? by : 0),
          rect.x1 - (borders.has(Border::right) ? by : 0),
          rect.y1 - (borders.has(Border::bottom) ? by : 0)};
}

void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders) {
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (has_area(rect)) {
    const gfx::Paint paint{.color = color};
    // the horizontal lines from side to side, the vertical ones between
    // them, so that no pixel is drawn twice
    if (borders.has(Border::top)) {
      canvas.fill_rect({rect.x0, rect.y0, rect.x1, rect.y0 + line_width},
                       paint);
    }
    if (borders.has(Border::bottom)) {
      canvas.fill_rect({rect.x0, rect.y1 - line_width, rect.x1, rect.y1},
                       paint);
    }
    if (borders.has(Border::left) && inner.y0 < inner.y1) {
      canvas.fill_rect({rect.x0, inner.y0, rect.x0 + line_width, inner.y1},
                       paint);
    }
    if (borders.has(Border::right) && inner.y0 < inner.y1) {
      canvas.fill_rect({rect.x1 - line_width, inner.y0, rect.x1, inner.y1},
                       paint);
    }
  }
  rect = inner;
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
}

void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, {.color = color});
  }
}

void draw_raised(gfx::Canvas& canvas, const gfx::RRect& shape,
                 const gfx::Color& color, const Shadow& shadow,
                 const gfx::Rect& room) {
  if (!has_area(shape.rect) || !has_area(room)) {
    return;
  }
  canvas.save();
  canvas.clip_rect(room);
  draw_shadow(canvas, shape, shadow);
  canvas.restore();
  canvas.fill_rrect(shape, {.color = color});
}

void draw_brackets(gfx::Canvas& canvas, const gfx::Rect& rect,
                   const gfx::Color& color, float line) {
  if (!has_area(rect)) {
    return;
  }
  const float thick = std::min({line, rect.width() / 2, rect.height() / 2});
  const float end = std::clamp(rect.height() / 2, thick, 2 * thick);
  for (const gfx::Rect& part :
       {gfx::Rect{rect.x0, rect.y0, rect.x1, rect.y0 + thick},
        gfx::Rect{rect.x0, rect.y1 - thick, rect.x1, rect.y1},
        gfx::Rect{rect.x0, rect.y0 + thick, rect.x0 + thick, rect.y0 + end},
        gfx::Rect{rect.x1 - thick, rect.y0 + thick, rect.x1, rect.y0 + end},
        gfx::Rect{rect.x0, rect.y1 - end, rect.x0 + thick, rect.y1 - thick},
        gfx::Rect{rect.x1 - thick, rect.y1 - end, rect.x1, rect.y1 - thick}}) {
    draw_face(canvas, part, color);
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
                         {.color = color, .stroke_width = arrow_stroke});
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

}  // namespace enlightenmentlook::details
