// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgreybirdlook/private/greybird_drawing.hpp>

#include <libgreybirdlook/private/greybird_colors.hpp>
#include <libgreybirdlook/private/greybird_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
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
#include <optional>

namespace greybirdlook::details {

using ngui::look::ControlState;

namespace {

// The font measured with: 10 pt at 96 dpi
constexpr float theme_font_size = 10.0F * 96 / 72;

// The signs in a box of mark_size; the check mark is cut off at its border
constexpr auto check_points =
    std::to_array<gfx::Point>({{4.6F, 6.45F}, {8.6F, 10.4F}, {15.5F, 3.5F}});
constexpr float check_stroke = 2.85F;
constexpr float dot_size = 6;
constexpr gfx::Rect bar_in_box{3, 6, 13, 10};
constexpr float bar_radius = 1.5F;

// The dashes of the focus
constexpr float dash_length = 2;
constexpr float dash_period = 3;
// a longer line has none: they would be too many to draw
constexpr float longest_dashed = 4096;

constexpr gfx::Color drop_shadow = hex(0x000000, 0.097F);

// The height of an arrow for its base, and the width of the line that rounds
// its corners
constexpr float arrow_height = 0.6F;
constexpr float arrow_rounding = 1.2F;

// A dashed line of a pixel in \a line, which is as wide or as high.
void draw_dashes(gfx::Canvas& canvas, const gfx::Rect& line,
                 const gfx::Paint& paint) {
  const bool horizontal = line.width() > line.height();
  const float from = horizontal ? line.x0 : line.y0;
  const float to = horizontal ? line.x1 : line.y1;
  if (!has_area(line)) {
    return;
  }
  if (to - from > longest_dashed) {
    canvas.fill_rect(line, paint);
    return;
  }
  const int count = static_cast<int>(std::ceil((to - from) / dash_period));
  for (int i = 0; i < count; i++) {
    const float start = from + (static_cast<float>(i) * dash_period);
    const float end = std::min(start + dash_length, to);
    const gfx::Rect dash = horizontal ? gfx::Rect{start, line.y0, end, line.y1}
                                      : gfx::Rect{line.x0, start, line.x1, end};
    if (has_area(dash)) {
      canvas.fill_rect(dash, paint);
    }
  }
}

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

gfx::RRect capsule_of(const gfx::Rect& rect) {
  const float radius =
      std::max(0.0F, std::min(rect.width(), rect.height()) / 2);
  return {.rect = rect, .radii = gfx::Radii::uniform(radius)};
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

gfx::Radii inner_radii(const gfx::Radii& radii, float by) {
  const auto inner = [by](float radius) { return std::max(0.0F, radius - by); };
  return {.tl = inner(radii.tl),
          .tr = inner(radii.tr),
          .br = inner(radii.br),
          .bl = inner(radii.bl)};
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

Face FaceShade::for_palette(const Palette& palette) const {
  return {.first = first.for_palette(palette),
          .from = from.for_palette(palette),
          .to = to.for_palette(palette),
          .last = last.has_value() ? std::optional(last->for_palette(palette))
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

gfx::Radii radii_of(float radius, BorderFlags borders) {
  const auto corner = [&](Border one, Border other) {
    return borders.has(one) && borders.has(other) ? radius : 0.0F;
  };
  return {.tl = corner(Border::top, Border::left),
          .tr = corner(Border::top, Border::right),
          .br = corner(Border::bottom, Border::right),
          .bl = corner(Border::bottom, Border::left)};
}

void draw_focus_line(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const gfx::Color& color) {
  if (!has_area(rect) ||
      !has_area(rect.inset_by_copy(line_width, line_width))) {
    return;
  }
  const gfx::Paint paint{.color = color.with_alpha(focus_opacity)};
  draw_dashes(canvas, {rect.x0, rect.y0, rect.x1, rect.y0 + line_width}, paint);
  draw_dashes(canvas, {rect.x0, rect.y1 - line_width, rect.x1, rect.y1}, paint);
  // the sides between them, so that no pixel is drawn twice
  const float top = rect.y0 + line_width;
  const float bottom = rect.y1 - line_width;
  draw_dashes(canvas, {rect.x0, top, rect.x0 + line_width, bottom}, paint);
  draw_dashes(canvas, {rect.x1 - line_width, top, rect.x1, bottom}, paint);
}

void draw_drop(gfx::Canvas& canvas, const gfx::RRect& shape) {
  if (has_area(shape.rect)) {
    canvas.fill_rrect({.rect = shape.rect.offset_by_copy(0, line_width),
                       .radii = shape.radii},
                      {.color = drop_shadow});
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
      canvas.save();
      canvas.clip_rect(box.inset_by_copy(unit, unit));
      canvas.stroke_polyline(
          points, false, {.color = color, .stroke_width = check_stroke * unit});
      canvas.restore();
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
  }
}

}  // namespace greybirdlook::details
