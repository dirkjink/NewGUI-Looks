// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_drawing.hpp>

#include <libjugendstillook/private/jugendstil_colors.hpp>

#include <liblookcommon/arrows.hpp>
#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/path.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace jugendstillook::details {

using ngui::look::ControlState;

float scaled(float length, const ngui::text::TextSystem& text) {
  return std::round(length * text.font_size(ngui::text::FontRole::plain) / 12);
}

gfx::Point center(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

gfx::Rect disk(gfx::Point point, float radius) {
  return {point.x - radius, point.y - radius, point.x + radius,
          point.y + radius};
}

gfx::Color edge_color(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return mix(muted(palette), palette.get(ColorRole::panel_background), 0.45F);
  }
  if (flags.has(ControlState::invalid)) {
    return palette.get(ColorRole::failure);
  }
  if (lookcommon::shows_focus(flags)) {
    return palette.get(ColorRole::keyboard_navigation);
  }
  return palette.get(ColorRole::control_border);
}

void inlay(gfx::Canvas& canvas, gfx::RRect shape, gfx::Color edge,
           gfx::Color trim, gfx::Color face, BorderFlags borders) {
  for (const auto color : {edge, trim, face}) {
    if (!lookcommon::has_area(shape.rect)) {
      return;
    }
    canvas.fill_rrect(shape, {.color = color});
    shape.rect = lookcommon::inset_sides(shape.rect, 1, borders);
    shape.radii = lookcommon::inner_radii(shape.radii, 1);
  }
}

void diamond(gfx::Canvas& canvas, gfx::Point point, float half_width,
             float half_height, gfx::Color color) {
  const auto [x, y] = point;
  const auto points = std::to_array<gfx::Point>({{x - half_width, y},
                                                 {x, y - half_height},
                                                 {x + half_width, y},
                                                 {x, y + half_height}});
  canvas.fill_convex_polygon(points, {.color = color});
}

void jewel(gfx::Canvas& canvas, gfx::Point point, float half_width,
           gfx::Color trim, gfx::Color inset) {
  const float h = half_width * 0.23F;
  const float offset = half_width * 1.35F;
  diamond(canvas, point, half_width, h, trim);
  diamond(canvas, point, half_width * 0.45F, h * 0.5F, inset);
  for (const float x : {point.x - offset, point.x + offset}) {
    diamond(canvas, {x, point.y}, half_width * 0.24F, h * 0.75F, trim);
  }
}

void check(gfx::Canvas& canvas, gfx::Rect square, gfx::Color color) {
  if (!lookcommon::has_area(square)) {
    return;
  }
  const auto [x, y] = center(square);
  const float r = std::min(square.width(), square.height()) / 2;
  gfx::Path path;
  path.move_to({x - (0.8F * r), y - (0.04F * r)});
  path.cubic_to({x - (0.56F * r), y - (0.15F * r)},
                {x - (0.36F * r), y - (0.04F * r)},
                {x - (0.18F * r), y + (0.18F * r)});
  path.cubic_to({x + (0.23F * r), y - (0.38F * r)},
                {x + (0.51F * r), y - (0.56F * r)},
                {x + (0.88F * r), y - (0.69F * r)});
  path.cubic_to({x + (0.38F * r), y - (0.2F * r)},
                {x + (0.1F * r), y + (0.22F * r)},
                {x - (0.17F * r), y + (0.77F * r)});
  path.cubic_to({x - (0.34F * r), y + (0.41F * r)},
                {x - (0.55F * r), y + (0.16F * r)},
                {x - (0.8F * r), y - (0.04F * r)});
  path.close();
  canvas.fill_path(path, {.color = color});
}

void arrow(gfx::Canvas& canvas, gfx::Rect box,
           ngui::look::ArrowDirection direction, gfx::Color color) {
  if (!lookcommon::has_area(box)) {
    return;
  }
  const float half =
      std::min({5.0F, box.width() * 0.38F, box.height() * 0.38F});
  if (lookcommon::is_diagonal(direction)) {
    lookcommon::draw_triangle_arrow(canvas, box, direction, color,
                                    {half * 2, half * 2});
    return;
  }
  const auto points =
      lookcommon::arrow_angle(box, direction, half, half * 0.62F);
  canvas.stroke_polyline(points, false,
                         {.color = color,
                          .stroke_width = std::min(2.0F, half * 0.52F),
                          .cap = gfx::Paint::Cap::round,
                          .join = gfx::Paint::Join::round});
}

}  // namespace jugendstillook::details
