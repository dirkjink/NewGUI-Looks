// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libathenalook/private/athena_drawing.hpp>

#include <libathenalook/private/athena_colors.hpp>
#include <libathenalook/private/athena_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace athenalook::details {

using lookcommon::triangle_in;
using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The font size the lengths of the look are for: 10 pt at 96 dpi.
constexpr float base_font_size = 40.0F / 3;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    base_font_size);
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ColorRole::window_tab);
}

Inks inks_of(const Palette& palette) {
  const gfx::Color paper = palette.get(ColorRole::panel_background);
  const gfx::Color ink = palette.get(ColorRole::panel_text);
  constexpr float every_other = 0.5F;
  constexpr float little = 0.25F;
  return {.paper = paper,
          .ink = ink,
          .gray = mixed(paper, ink, every_other),
          .tint = mixed(paper, ink, little)};
}

gfx::Color line_color(const Palette& palette, ControlStateFlags flags) {
  const Inks inks = inks_of(palette);
  return flags.has(ControlState::disabled) ? inks.gray : inks.ink;
}

bool is_marked(ControlStateFlags flags) {
  return flags.has_any(ControlState::focused | ControlState::hover |
                       ControlState::clicked) &&
         !flags.has(ControlState::disabled);
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side) {
  const float half = std::ceil(side / 2);
  gfx::Size size{side, side};
  if (direction == ArrowDirection::up || direction == ArrowDirection::down) {
    size.h = half;
  } else if (direction == ArrowDirection::left ||
             direction == ArrowDirection::right) {
    size.w = half;
  }
  if (const gfx::Rect box = box_in(rect, size); has_area(box)) {
    canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
  }
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  // in parts of the box
  constexpr auto mark =
      std::to_array<gfx::Point>({{0.1F, 0.55F}, {0.4F, 0.85F}, {0.9F, 0.15F}});
  constexpr float stroke = 0.18F;
  std::array<gfx::Point, mark.size()> points{};
  std::ranges::transform(mark, points.begin(), [&](const gfx::Point& point) {
    return gfx::Point{box.x0 + (point.x * box.width()),
                      box.y0 + (point.y * box.height())};
  });
  canvas.stroke_polyline(
      points, false,
      {.color = color,
       .stroke_width =
           std::max(line_width, stroke * std::min(box.width(), box.height()))});
}

}  // namespace athenalook::details
