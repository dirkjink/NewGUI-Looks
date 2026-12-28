// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmaterialook/private/materia_drawing.hpp>

#include <libmaterialook/private/materia_colors.hpp>
#include <libmaterialook/private/materia_control_look.hpp>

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
#include <optional>

namespace materialook::details {

using ngui::look::ControlState;

namespace {

// The font measured with: 10 pt at 96 dpi
constexpr float theme_font_size = 10.0F * 96 / 72;

// Check boxes and radio buttons in a box of mark_size
constexpr float check_inset = 3;
constexpr float check_radius = 2;
constexpr float radio_inset = 2;
constexpr float mark_stroke = 2;
constexpr auto check_points =
    std::to_array<gfx::Point>({{5.7F, 11.3F}, {10, 15.6F}, {18.3F, 7.3F}});
constexpr float dot_size = 10;
constexpr gfx::Rect bar_in_box{7, 11, 17, 13};

// The veil around what is on
constexpr float accent_halo_opacity = 0.12F;

// The height of an arrow for its base
constexpr float arrow_height = 0.5F;

// The sign of a check box in \a box, whose unit is a pixel in the theme.
void draw_check_sign(gfx::Canvas& canvas, const gfx::Rect& box, float unit,
                     Sign sign, const gfx::Color& color) {
  if (sign == Sign::bar) {
    canvas.fill_rect(
        {box.x0 + (bar_in_box.x0 * unit), box.y0 + (bar_in_box.y0 * unit),
         box.x0 + (bar_in_box.x1 * unit), box.y0 + (bar_in_box.y1 * unit)},
        {.color = color});
    return;
  }
  std::array<gfx::Point, check_points.size()> points{};
  std::ranges::transform(
      check_points, points.begin(), [&](const gfx::Point& point) {
        return gfx::Point{box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
      });
  canvas.stroke_polyline(points, false,
                         {.color = color, .stroke_width = mark_stroke * unit});
}

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

gfx::Color ink(const Palette& palette, float opacity) {
  return palette.is_dark() ? hex(0xFFFFFF, opacity) : hex(0x000000, opacity);
}

gfx::Color gray(const Palette& palette, float opacity) {
  return over(ink(palette, opacity),
              palette.get(ngui::look::ColorRole::panel_background));
}

float veil_opacity(ControlStateFlags flags, float hovered) {
  if (flags.has(ControlState::disabled)) {
    return 0;
  }
  if (flags.has(ControlState::clicked)) {
    return both(hovered, wave_opacity);
  }
  return flags.has_any(ControlState::hover | ControlState::focused) ? hovered
                                                                    : 0;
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

gfx::Color faded(const Palette& palette, const gfx::Color& color,
                 float opacity) {
  return over(color.with_alpha(opacity),
              palette.get(ngui::look::ColorRole::panel_background));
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

void draw_halo(gfx::Canvas& canvas, const Palette& palette,
               const gfx::Rect& area, ControlStateFlags flags, bool accented) {
  // the accent's is stronger
  const float opacity =
      veil_opacity(flags, accented ? accent_halo_opacity : hover_opacity);
  if (!has_area(area) || !(opacity > 0)) {
    return;
  }
  canvas.fill_ellipse(
      area, {.color = accented ? accent_of(palette).with_alpha(opacity)
                               : ink(palette, opacity)});
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half) {
  const gfx::Rect box = square_in(rect, 2 * half);
  if (!has_area(box)) {
    return;
  }
  const float x = (box.x0 + box.x1) / 2;
  const float y = (box.y0 + box.y1) / 2;
  const float wide = box.width() / 2;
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
}

void draw_mark_box(gfx::Canvas& canvas, const Palette& palette,
                   const gfx::Rect& box, const gfx::Color& below,
                   const Mark& mark) {
  const float unit = box.width() / mark_size;
  if (!has_area(box) || !(unit > 0)) {
    return;
  }
  gfx::Color color = ink(palette, hint_opacity);
  if (mark.is_disabled) {
    color = ink(palette, inactive_opacity);
  } else if (mark.sign.has_value()) {
    color = accent_of(palette);
  }
  const gfx::Color surface = over(color, below);

  const float inset = (mark.is_round ? radio_inset : check_inset) * unit;
  const gfx::Rect outer = box.inset_by_copy(inset, inset);
  const float line = mark_stroke * unit;
  if (!mark.is_round && mark.sign.has_value()) {
    // the theme cuts the sign out of the surface
    canvas.fill_rrect(
        {.rect = outer, .radii = gfx::Radii::uniform(check_radius * unit)},
        {.color = surface});
    draw_check_sign(canvas, box, unit, *mark.sign,
                    mark.is_disabled ? below : legible_on(below, surface));
    return;
  }
  const gfx::RRect shape =
      mark.is_round
          ? capsule_of(outer)
          : gfx::RRect{.rect = outer,
                       .radii = gfx::Radii::uniform(check_radius * unit)};
  const gfx::RRect hole{.rect = outer.inset_by_copy(line, line),
                        .radii = inner_radii(shape.radii, line)};
  canvas.fill_ring(shape, hole, {.color = surface});
  if (mark.sign.has_value()) {
    canvas.fill_ellipse(square_in(box, dot_size * unit), {.color = surface});
  }
}

}  // namespace materialook::details
