// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libdeepinlook/private/deepin_drawing.hpp>

#include <libdeepinlook/private/deepin_colors.hpp>
#include <libdeepinlook/private/deepin_control_look.hpp>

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

namespace deepinlook::details {

using ngui::look::ControlState;

namespace {

// The font measured with: 10.5 pt at 96 dpi
constexpr float theme_font_size = 10.5F * 96 / 72;

// The middle of the check mark's line in a box of mark_size
constexpr auto check_points =
    std::to_array<gfx::Point>({{4.1F, 8.1F}, {7.35F, 11.2F}, {16.1F, 0.1F}});
constexpr float check_stroke = 2.9F;

// The height of an arrow for its base, and the width of the line that rounds
// its corners
constexpr float arrow_height = 0.6F;
constexpr float arrow_rounding = 1;

// What a disabled accent keeps of its color, and the text on it
constexpr float disabled_light = 0.4F;
constexpr float disabled_dark = 0.3F;
constexpr Shade on_disabled{.light = hex(0xFAFAFA), .dark = hex(0x626366)};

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

gfx::Color faded(const Palette& palette, const gfx::Color& color) {
  return over(
      color.with_alpha(palette.is_dark() ? disabled_dark : disabled_light),
      palette.get(ngui::look::ColorRole::panel_background));
}

gfx::Color faded_text(const Palette& palette) {
  return on_disabled.for_palette(palette);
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
  return {.from = from.for_palette(palette), .to = to.for_palette(palette)};
}

Face FaceTones::for_palette(const Palette& palette) const {
  const gfx::Color accent = accent_of(palette);
  return {.from = from.of(accent, palette), .to = to.of(accent, palette)};
}

gfx::Paint falling_paint(const gfx::Rect& rect, const Face& face) {
  if (face.from == face.to) {
    return {.color = face.from};
  }
  return {.gradient =
              gfx::LinearGradient{.p0 = {rect.x0, rect.y0},
                                  .p1 = {rect.x0, rect.y1},
                                  .stops = {{{.offset = 0, .color = face.from},
                                             {.offset = 1, .color = face.to}}},
                                  .count = 2}};
}

void draw_face(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face) {
  if (has_area(shape.rect)) {
    canvas.fill_rrect(shape, falling_paint(shape.rect, face));
  }
}

void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face,
              const gfx::Color& veil, BorderFlags borders) {
  // the border's color below all of it: a ring beside the surface would leave
  // a seam
  draw_face(canvas, shape,
            {.from = over(veil, face.from), .to = over(veil, face.to)});
  draw_face(canvas,
            {.rect = inset_sides(shape.rect, line_width, borders),
             .radii = inner_radii(shape.radii, line_width)},
            face);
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

void draw_focused(gfx::Canvas& canvas, const Palette& palette,
                  const gfx::RRect& shape, const gfx::Color& ring,
                  const std::optional<Face>& face) {
  if (!has_area(shape.rect)) {
    return;
  }
  const auto inner = [&shape](float by) {
    return gfx::RRect{.rect = shape.rect.inset_by_copy(by, by),
                      .radii = inner_radii(shape.radii, by)};
  };
  const gfx::RRect gap = inner(ring_width);
  if (!has_area(gap.rect)) {
    draw_face(canvas, shape, plain_face(ring));
    return;
  }
  canvas.fill_ring(shape, gap, {.color = ring});
  if (face.has_value()) {
    draw_face(
        canvas, gap,
        plain_face(palette.get(ngui::look::ColorRole::document_background)));
    draw_face(canvas, inner(focus_inset), *face);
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

}  // namespace deepinlook::details
