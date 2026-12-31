// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libambiancelook/private/ambiance_drawing.hpp>

#include <libambiancelook/private/ambiance_control_look.hpp>

#include <liblookcommon/arrows.hpp>
#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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

namespace ambiancelook::details {

using lookcommon::Dashes;
using lookcommon::draw_dashed;
using lookcommon::draw_rounded_arrow;
namespace {

// The font measured with: 10 pt at 96 dpi
constexpr float theme_font_size = 10.0F * 96 / 72;

// The signs in a box of mark_size; the check mark leaves it at the top right
constexpr auto check_points =
    std::to_array<gfx::Point>({{2.4F, 6.2F}, {4.9F, 8.7F}, {10, 3.2F}});
constexpr float check_stroke = 2;
constexpr float dot_size = 5;
constexpr gfx::Rect bar_in_box{2, 5, 10, 7};
constexpr float bar_radius = 0;
// the signs of a switch, within a box of mark_size
constexpr float sign_inset = 1;
constexpr float sign_stroke = 2;

// The dashes of the focus
constexpr Dashes dashes{.length = 1, .period = 2};
// a longer line has none: they would be too many to draw

// The height of an arrow for its base, and the width of the line that rounds
// its corners
constexpr float arrow_height = 0.5F;
constexpr float arrow_rounding = 1.2F;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ngui::look::ColorRole::status_bar);
}

void draw_face(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face) {
  if (!has_area(shape.rect)) {
    return;
  }
  const gfx::Rect& rect = shape.rect;
  canvas.fill_rrect(shape, falling_paint(rect, face.from, face.to));
  const auto draw_row = [&](float from, float to, const gfx::Color& color) {
    canvas.save();
    canvas.clip_rect({rect.x0, from, rect.x1, to});
    canvas.fill_rrect(shape, {.color = color});
    canvas.restore();
  };
  if (face.first != face.from) {
    draw_row(rect.y0, std::min(rect.y0 + line_width, rect.y1), face.first);
  }
  if (face.last.has_value()) {
    draw_row(std::max(rect.y1 - line_width, rect.y0), rect.y1, *face.last);
  }
}

namespace {

// The rows of a border above and below, over its sides' color.
void draw_line_rows(gfx::Canvas& canvas, const gfx::RRect& shape,
                    const Line& line, BorderFlags borders) {
  const gfx::Rect& rect = shape.rect;
  const auto draw_row = [&](float from, float to, const gfx::Color& color) {
    canvas.save();
    canvas.clip_rect({rect.x0, from, rect.x1, to});
    canvas.fill_rrect(shape, {.color = color});
    canvas.restore();
  };
  if (line.top != line.side && borders.has(Border::top)) {
    draw_row(rect.y0, rect.y0 + line_width, line.top);
  }
  if (line.bottom != line.side && borders.has(Border::bottom)) {
    draw_row(rect.y1 - line_width, rect.y1, line.bottom);
  }
}

}  // namespace

void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape,
              const std::optional<Face>& face, const Line& line,
              BorderFlags borders) {
  if (!has_area(shape.rect)) {
    return;
  }
  const gfx::RRect inner{.rect = inset_sides(shape.rect, line_width, borders),
                         .radii = inner_radii(shape.radii, line_width)};
  if (!has_area(inner.rect)) {
    canvas.fill_rrect(shape, {.color = line.side});
    return;
  }
  if (face.has_value()) {
    // the border's color below all of it: a ring beside the surface would
    // leave a seam
    canvas.fill_rrect(shape, {.color = line.side});
    draw_line_rows(canvas, shape, line, borders);
    draw_face(canvas, inner, *face);
  } else {
    canvas.fill_ring(shape, inner, {.color = line.side});
  }
}

void draw_focus_line(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const gfx::Color& color) {
  draw_dashed(canvas, rect, color, dashes);
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half) {
  draw_rounded_arrow(
      canvas, rect, direction, color,
      {.half = half, .height = arrow_height, .rounding = arrow_rounding});
}

void draw_sign(gfx::Canvas& canvas, const gfx::Rect& box, Sign sign,
               const gfx::Color& color) {
  const float unit = box.width() / mark_size;
  if (!has_area(box) || !(unit > 0)) {
    return;
  }
  switch (sign) {
    case Sign::check: {
      std::array<gfx::Point, check_points.size()> points{};
      std::ranges::transform(check_points, points.begin(),
                             [&](const gfx::Point& point) {
                               return gfx::Point{box.x0 + (point.x * unit),
                                                 box.y0 + (point.y * unit)};
                             });
      canvas.stroke_polyline(
          points, false, {.color = color, .stroke_width = check_stroke * unit});
      break;
    }
    case Sign::dot:
      canvas.fill_ellipse(square_in(box, dot_size * unit), {.color = color});
      break;
    case Sign::bar:
      canvas.fill_rrect({.rect = {box.x0 + (bar_in_box.x0 * unit),
                                  box.y0 + (bar_in_box.y0 * unit),
                                  box.x0 + (bar_in_box.x1 * unit),
                                  box.y0 + (bar_in_box.y1 * unit)},
                         .radii = gfx::Radii::uniform(bar_radius * unit)},
                        {.color = color});
      break;
    case Sign::line: {
      const float x = (box.x0 + box.x1) / 2;
      const float half = sign_stroke * unit / 2;
      canvas.fill_rect({x - half, box.y0 + (sign_inset * unit), x + half,
                        box.y1 - (sign_inset * unit)},
                       {.color = color});
      break;
    }
    case Sign::ring: {
      const gfx::Rect outer =
          box.inset_by_copy(sign_inset * unit, sign_inset * unit);
      canvas.fill_ring(capsule_of(outer),
                       capsule_of(outer.inset_by_copy(sign_stroke * unit,
                                                      sign_stroke * unit)),
                       {.color = color});
      break;
    }
  }
}

}  // namespace ambiancelook::details
