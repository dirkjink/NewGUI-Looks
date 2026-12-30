// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libraleighlook/private/raleigh_drawing.hpp>

#include <libraleighlook/private/raleigh_colors.hpp>
#include <libraleighlook/private/raleigh_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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

namespace raleighlook::details {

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

void draw_raised_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const Surface& surface, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  // the black line has the corners, and the dark one inside it too
  draw_edge(canvas, rect, surface.light, line_color, borders);
  gfx::Rect inner = inset_sides(rect, line_width, borders);
  draw_lines(canvas, inner, surface.dark, borders & ~upper_sides);
}

void draw_sunk_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                    const Surface& surface, const gfx::Color& rim,
                    const gfx::Color& inner, BorderFlags borders) {
  // here the lines above and at the left have the corners
  const gfx::Rect inside = inset_sides(rect, line_width, borders);
  gfx::Rect edge = rect;
  draw_lines(canvas, edge, surface.light, borders & ~upper_sides);
  edge = rect;
  draw_lines(canvas, edge, surface.dark, borders & upper_sides);
  edge = inside;
  draw_lines(canvas, edge, rim, borders & ~upper_sides);
  edge = inside;
  draw_lines(canvas, edge, inner, borders & upper_sides);
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const Surface& surface, Relief relief, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  fill(canvas, rect, surface.face);
  switch (relief) {
    case Relief::raised:
      draw_raised_edge(canvas, rect, surface, borders);
      break;
    case Relief::sunk:
      draw_sunk_edge(canvas, rect, surface, surface.face, line_color, borders);
      break;
    case Relief::groove: {
      gfx::Rect edge = rect;
      draw_lines(canvas, edge, surface.light, borders & ~upper_sides);
      edge = rect;
      draw_lines(canvas, edge, surface.dark, borders & upper_sides);
      break;
    }
  }
}

void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color) {
  lookcommon::draw_dotted_sides(canvas, rect, color);
}

void draw_groove(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const Surface& surface) {
  if (!has_area(rect)) {
    return;
  }
  // both pixels at its start are dark, both at its end are light
  if (rect.width() < rect.height()) {
    const float x = rect.x0 + line_width;
    fill(canvas, rect, surface.light);
    fill(canvas, {rect.x0, rect.y0, x, rect.y1 - line_width}, surface.dark);
    fill(canvas, {x, rect.y0, rect.x1, rect.y0 + line_width}, surface.dark);
    return;
  }
  const float y = rect.y0 + line_width;
  fill(canvas, rect, surface.light);
  fill(canvas, {rect.x0, rect.y0, rect.x1 - line_width, y}, surface.dark);
  fill(canvas, {rect.x0, y, rect.x0 + line_width, rect.y1}, surface.dark);
}

void draw_dots(gfx::Canvas& canvas, const gfx::Rect& rect,
               const Surface& surface, layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  constexpr float size = 3;
  constexpr float period = 5;
  constexpr float most = 7;
  constexpr auto dot = std::to_array<std::string_view>({"ll.", "l.#", ".##"});
  const bool upright = orientation == layout::Orientation::vertical;
  const float run = upright ? rect.height() : rect.width();
  const float depth = upright ? rect.width() : rect.height();
  const float count = std::min(std::floor((run - size) / period) + 1, most);
  if (count < 1 || depth < size) {
    return;
  }
  const float length = ((count - 1) * period) + size;
  const gfx::Rect row =
      box_in(rect, upright ? gfx::Size{size, length} : gfx::Size{length, size});
  for (int i = 0; i < static_cast<int>(count); i++) {
    const float along = static_cast<float>(i) * period;
    const gfx::Rect place =
        gfx::Rect{row.x0, row.y0, row.x0 + size, row.y0 + size}.offset_by_copy(
            upright ? 0 : along, upright ? along : 0);
    draw_pattern(canvas, place, dot, 'l', surface.light);
    draw_pattern(canvas, place, dot, '#', line_color);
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

}  // namespace raleighlook::details
