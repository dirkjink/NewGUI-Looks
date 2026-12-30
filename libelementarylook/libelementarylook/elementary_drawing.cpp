// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libelementarylook/private/elementary_drawing.hpp>

#include <libelementarylook/private/elementary_colors.hpp>
#include <libelementarylook/private/elementary_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace elementarylook::details {

namespace {

// The theme's font: 9 pt at 96 dpi
constexpr float theme_font_size = 9.0F * 96 / 72;

// The check mark in a box of 15
constexpr float check_box_size = 15;
constexpr auto check_points =
    std::to_array<gfx::Point>({{2.4F, 7.6F}, {6.5F, 11}, {12.6F, 3.6F}});
constexpr float check_stroke = 2.6F;

// The height of an arrow for its base, and the width of the line that rounds
// its corners
constexpr float arrow_height = 0.6F;
constexpr float arrow_rounding = 1.2F;

// The accent in the ring of the focus and below selected text
constexpr float ring_opacity = 0.3F;
constexpr float pale_opacity = 0.25F;
constexpr float pale_factor = 0.57F;
constexpr float pale_light = 0.02F;
constexpr float text_factor = 0.5F;
constexpr float text_light = 0.77F;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ngui::look::ColorRole::control_highlight);
}

gfx::RRect capsule_of(const gfx::Rect& rect) {
  const float radius =
      std::max(0.0F, std::min(rect.width(), rect.height()) / 2);
  return {.rect = rect, .radii = gfx::Radii::uniform(radius)};
}

Face FaceShade::for_palette(const Palette& palette) const {
  return {.first = first.for_palette(palette),
          .from = from.for_palette(palette),
          .to = to.for_palette(palette),
          .edge = edge.has_value() ? std::optional(edge->for_palette(palette))
                                   : std::nullopt};
}

gfx::Paint falling_paint(const gfx::Rect& rect, const gfx::Color& from,
                         const gfx::Color& to) {
  if (from == to) {
    return {.color = from};
  }
  return {
      .gradient = gfx::LinearGradient{
          .p0 = {rect.x0, rect.y0},
          .p1 = {rect.x0, rect.y1},
          .stops = {{{.offset = 0, .color = from}, {.offset = 1, .color = to}}},
          .count = 2}};
}

void draw_face(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face) {
  if (!has_area(shape.rect)) {
    return;
  }
  gfx::RRect body = shape;
  if (face.edge.has_value()) {
    canvas.fill_rrect(shape, {.color = *face.edge});
    body = {.rect = shape.rect.inset_by_copy(line_width, line_width),
            .radii = inner_radii(shape.radii, line_width)};
  }
  if (has_area(body.rect)) {
    canvas.fill_rrect(body, falling_paint(body.rect, face.from, face.to));
  }
  if (face.first != face.from) {
    const gfx::Rect& rect = shape.rect;
    canvas.save();
    canvas.clip_rect(
        {rect.x0, rect.y0, rect.x1, std::min(rect.y0 + line_width, rect.y1)});
    canvas.fill_rrect(shape, {.color = face.first});
    canvas.restore();
  }
}

void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape,
              const std::optional<Face>& face, const gfx::Color& line,
              BorderFlags borders) {
  if (!has_area(shape.rect)) {
    return;
  }
  const gfx::RRect inner{.rect = inset_sides(shape.rect, line_width, borders),
                         .radii = inner_radii(shape.radii, line_width)};
  if (!has_area(inner.rect)) {
    canvas.fill_rrect(shape, {.color = line});
    return;
  }
  if (face.has_value()) {
    // the border's color below all of it: a ring beside the surface would
    // leave a seam
    canvas.fill_rrect(shape, {.color = line});
    draw_face(canvas, inner, *face);
  } else {
    canvas.fill_ring(shape, inner, {.color = line});
  }
}

void draw_focus_ring(gfx::Canvas& canvas, const Palette& palette,
                     const gfx::RRect& inner, float width) {
  if (!has_area(inner.rect)) {
    return;
  }
  // inner_radii() with a negative inset gives the outer ones
  canvas.fill_ring({.rect = inner.rect.inset_by_copy(-width, -width),
                    .radii = inner_radii(inner.radii, -width)},
                   inner,
                   {.color = accent_of(palette).with_alpha(ring_opacity)});
}

gfx::Color focused_line(const Palette& palette, const gfx::Color& usual) {
  return palette.is_dark() ? usual : accent_of(palette);
}

gfx::Color pale_accent(const Palette& palette, const gfx::Color& under) {
  const gfx::Color accent = accent_of(palette);
  return palette.is_dark()
             ? over(hex(0xFFFFFF, pale_light), darker(accent, pale_factor))
             : over(accent.with_alpha(pale_opacity), under);
}

gfx::Color accent_text(const Palette& palette) {
  const gfx::Color accent = accent_of(palette);
  return palette.is_dark() ? over(hex(0xFFFFFF, text_light), accent)
                           : darker(accent, text_factor);
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half) {
  const gfx::Rect box = square_in(rect, 2 * half);
  if (!has_area(box)) {
    return;
  }
  const float x = (box.x0 + box.x1) / 2;
  const float y = (box.y0 + box.y1) / 2;
  const float rounding = std::min(arrow_rounding, box.width() / 4);
  const float wide = (box.width() - rounding) / 2;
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
  canvas.fill_convex_polygon(points, {.color = color});
  canvas.stroke_polyline(points, true,
                         {.color = color,
                          .stroke_width = rounding,
                          .join = gfx::Paint::Join::round});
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
  canvas.stroke_polyline(points, false,
                         {.color = color, .stroke_width = check_stroke * unit});
}

}  // namespace elementarylook::details
