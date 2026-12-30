// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmistlook/private/mist_drawing.hpp>

#include <libmistlook/private/mist_colors.hpp>
#include <libmistlook/private/mist_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <string_view>

namespace mistlook::details {

using lookcommon::is_diagonal;
using lookcommon::triangle_in;
using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The font size the lengths of the look are for.
constexpr float base_font_size = 12;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    base_font_size);
}

Theme theme_of(const Palette& palette) {
  return make_theme(palette.get(ColorRole::panel_background),
                    palette.get(ColorRole::list_selected_background));
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

namespace {

constexpr BorderFlags upper_sides = BorderFlags(Border::left) | Border::top;

}  // namespace

void draw_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& upper, const gfx::Color& lower,
               BorderFlags borders) {
  if (has_area(rect)) {
    gfx::Rect line = rect;
    draw_lines(canvas, line, lower, borders & ~upper_sides);
    line = rect;
    if (borders.has(Border::right)) {
      line.x1 -= line_width;
    }
    if (borders.has(Border::bottom)) {
      line.y1 -= line_width;
    }
    draw_lines(canvas, line, upper, borders & upper_sides);
  }
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const Surface& surface, Relief relief, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  fill(canvas, rect, surface.face);
  switch (relief) {
    case Relief::raised:
      draw_edge(canvas, rect, surface.light, surface.dark, borders);
      break;
    case Relief::sunk:
      draw_edge(canvas, rect, surface.dark, surface.light, borders);
      break;
    case Relief::flat:
      draw_edge(canvas, rect, surface.dark, surface.dark, borders);
      break;
  }
}

void draw_dots(gfx::Canvas& canvas, const gfx::Rect& rect,
               const Surface& surface, layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  constexpr float size = 3;
  constexpr float period = 4;
  constexpr float most = 3;
  constexpr auto dot = std::to_array<std::string_view>({"dd.", "d.l", ".ll"});
  const bool upright = orientation == layout::Orientation::vertical;
  const float run = upright ? rect.height() : rect.width();
  const float depth = upright ? rect.width() : rect.height();
  const float count = std::min(std::floor((run - size) / period) + 1, most);
  if (count < 1 || depth < size) {
    return;
  }
  const float length = ((count - 1) * period) + size;
  // of an odd rest the larger part lies before the row
  const float before = std::ceil((run - length) / 2);
  const float beside = std::floor((depth - size) / 2);
  const gfx::Point start{rect.x0 + (upright ? beside : before),
                         rect.y0 + (upright ? before : beside)};
  for (int i = 0; i < static_cast<int>(count); i++) {
    const float along = static_cast<float>(i) * period;
    const gfx::Rect place =
        gfx::Rect{start.x, start.y, start.x + size, start.y + size}
            .offset_by_copy(upright ? 0 : along, upright ? along : 0);
    draw_pattern(canvas, place, dot, 'd', surface.dark);
    draw_pattern(canvas, place, dot, 'l', surface.light);
  }
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side) {
  if (!has_area(rect)) {
    return;
  }
  if (is_diagonal(direction)) {
    if (const gfx::Rect box = box_in(rect, {side, side}); has_area(box)) {
      canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
    }
    return;
  }
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const float room = std::min(side, upright ? rect.width() : rect.height()) - 1;
  constexpr float longest = 255;
  const int half =
      static_cast<int>(std::floor(std::clamp(room, 0.0F, longest) / 2));
  const float base = static_cast<float>(2 * half) + 1;
  const float depth = static_cast<float>(half) + 1;
  const gfx::Rect box =
      box_in(rect, upright ? gfx::Size{base, depth} : gfx::Size{depth, base});
  const bool back =
      direction == ArrowDirection::up || direction == ArrowDirection::left;
  // a row across the arrow for each step from its base to its tip
  for (int i = 0; i <= half; i++) {
    const auto inset = static_cast<float>(i);
    const float along = back ? depth - inset - 1 : inset;
    fill(canvas,
         upright ? gfx::Rect{box.x0 + inset, box.y0 + along, box.x1 - inset,
                             box.y0 + along + 1}
                 : gfx::Rect{box.x0 + along, box.y0 + inset, box.x0 + along + 1,
                             box.y1 - inset},
         color);
  }
}

gfx::Rect check_mark_in(const gfx::Rect& box) {
  constexpr float size = 9;
  constexpr float inset = 2;
  const float by = std::round(box.width() * inset / size);
  return box.inset_by_copy(by, by);
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box, const Theme& theme,
                const gfx::Color& mark) {
  fill(canvas, box, theme.field);
  gfx::Rect line = box;
  draw_lines(canvas, line, surface_of(theme.paper).dark);
  fill(canvas, check_mark_in(box), mark);
}

}  // namespace mistlook::details
