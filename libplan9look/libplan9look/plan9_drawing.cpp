// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplan9look/private/plan9_drawing.hpp>

#include <libplan9look/private/plan9_colors.hpp>
#include <libplan9look/private/plan9_control_look.hpp>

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

namespace plan9look::details {

using lookcommon::triangle_in;
using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The font size the lengths of the look are for, whose lines are as high as
// those of the font measured with: 16 pixels.
constexpr float base_font_size = 12;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    base_font_size);
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ColorRole::window_border);
}

const Theme& theme_of(const Palette& palette) {
  return theme_for(palette.get(ColorRole::panel_background));
}

gfx::Color line_color(const Palette& palette, ControlStateFlags flags) {
  const Theme& theme = theme_of(palette);
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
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

void draw_cross(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  // in parts of the box, whose lines the strokes stay away from
  constexpr float from = 0.25F;
  constexpr float to = 0.75F;
  constexpr float stroke = 0.14F;
  const float side = std::min(box.width(), box.height());
  const auto at = [&](float x, float y) {
    return gfx::Point{box.x0 + (x * box.width()), box.y0 + (y * box.height())};
  };
  for (const auto& line :
       {std::to_array<gfx::Point>({at(from, from), at(to, to)}),
        std::to_array<gfx::Point>({at(from, to), at(to, from)})}) {
    canvas.stroke_polyline(line, false,
                           {.color = color, .stroke_width = stroke * side});
  }
}

}  // namespace plan9look::details
