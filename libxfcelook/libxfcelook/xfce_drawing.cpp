// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libxfcelook/private/xfce_drawing.hpp>

#include <libxfcelook/private/xfce_colors.hpp>
#include <libxfcelook/private/xfce_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>

namespace xfcelook::details {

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

// \a rect without its corners at the sides in \a borders: the lines of its
// sides, each as draw(side, line).
template <typename Draw>
void for_sides(const gfx::Rect& rect, BorderFlags borders, float cut,
               const Draw& draw) {
  const auto from = [&](Border side) { return borders.has(side) ? cut : 0; };
  const float left = rect.x0 + from(Border::left);
  const float right = rect.x1 - from(Border::right);
  const float top = rect.y0 + from(Border::top);
  const float bottom = rect.y1 - from(Border::bottom);
  if (borders.has(Border::top)) {
    draw(Border::top, gfx::Rect{left, rect.y0, right, rect.y0 + line_width});
  }
  if (borders.has(Border::left)) {
    draw(Border::left, gfx::Rect{rect.x0, top, rect.x0 + line_width, bottom});
  }
  if (borders.has(Border::bottom)) {
    draw(Border::bottom, gfx::Rect{left, rect.y1 - line_width, right, rect.y1});
  }
  if (borders.has(Border::right)) {
    draw(Border::right, gfx::Rect{rect.x1 - line_width, top, rect.x1, bottom});
  }
}

constexpr BorderFlags upper_sides = BorderFlags(Border::left) | Border::top;

// Whether there is anything inside the two lines of a box.
bool has_edges(const gfx::Rect& rect) {
  constexpr float least = 4;
  return has_area(rect) && rect.width() >= least && rect.height() >= least;
}

// The line around a box, whose corners are lighter.
void draw_outline(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& line, const gfx::Color& corner,
                  BorderFlags borders) {
  gfx::Rect frame = rect;
  draw_lines(canvas, frame, corner, borders);
  for_sides(rect, borders, line_width,
            [&](Border /*side*/, const gfx::Rect& side) {
              fill(canvas, side, line);
            });
}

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

void draw_gradient(gfx::Canvas& canvas, const gfx::Rect& area,
                   const gfx::Rect& whole, const Surface& surface, Fall fall) {
  if (!has_area(area) || !has_area(whole)) {
    return;
  }
  if (fall == Fall::none) {
    fill(canvas, area, surface.face);
    return;
  }
  // the first pixel of the box has the first color, one behind it the last
  constexpr float half = 0.5F;
  const gfx::Point start{whole.x0 + half, whole.y0 + half};
  const gfx::Point end = fall == Fall::down
                             ? gfx::Point{start.x, start.y + whole.height()}
                             : gfx::Point{start.x + whole.width(), start.y};
  canvas.fill_rect(area, {.gradient = gfx::LinearGradient{
                              .p0 = start,
                              .p1 = end,
                              .stops = {{{.offset = 0, .color = surface.from},
                                         {.offset = 1, .color = surface.to}}},
                              .count = 2}});
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const Surface& surface, const BoxStyle& style) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect inside = inset_sides(rect, line_width, style.borders);
  draw_gradient(canvas, inside, rect, surface, style.fall);
  if (!has_edges(rect)) {
    gfx::Rect line = rect;
    draw_lines(canvas, line, surface.dark, style.borders);
    return;
  }
  switch (style.relief) {
    case Relief::raised:
      draw_edge(canvas, inside, surface.light, surface.mid, style.borders);
      draw_outline(canvas, rect, surface.dark, surface.mid, style.borders);
      break;
    case Relief::sunk:
    case Relief::hollow: {
      const bool hollow = style.relief == Relief::hollow;
      gfx::Rect edge = inside;
      // here the corners belong to the dark edge
      draw_lines(canvas, edge, surface.light, style.borders & ~upper_sides);
      edge = inside;
      draw_lines(canvas, edge, hollow ? surface.dark : surface.mid,
                 style.borders & upper_sides);
      draw_outline(canvas, rect, surface.dark,
                   hollow ? surface.dark : surface.mid, style.borders);
      break;
    }
  }
}

void draw_field_frame(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const Surface& surface, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  if (has_edges(rect)) {
    const gfx::Rect inside = inset_sides(rect, line_width, borders);
    gfx::Rect edge = inside;
    draw_lines(canvas, edge, surface.light, borders & ~upper_sides);
    edge = inside;
    draw_lines(canvas, edge, surface.mid, borders & upper_sides);
  }
  draw_outline(canvas, rect, surface.dark, surface.mid, borders);
}

void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color) {
  lookcommon::draw_dotted_sides(canvas, rect, color);
}

void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect,
               const Surface& surface, float length,
               layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  const bool upright = orientation == layout::Orientation::vertical;
  constexpr float period = 2 * line_width;
  constexpr float most = 5;
  // the edges of the thumb stay free
  constexpr float room = 6;
  const float run = upright ? rect.height() : rect.width();
  const float depth = upright ? rect.width() : rect.height();
  const float fitting = std::min(std::floor((run - room) / period), most);
  if (fitting < 1 || depth < length) {
    return;
  }
  const int count = static_cast<int>(fitting);
  const gfx::Size size{length, static_cast<float>(count) * period};
  const gfx::Rect area =
      box_in(rect, upright ? size : gfx::Size{size.h, size.w});
  for (int i = 0; i < 2 * count; i++) {
    const float at = static_cast<float>(i) * line_width;
    fill(canvas,
         upright ? gfx::Rect{area.x0, area.y0 + at, area.x1,
                             area.y0 + at + line_width}
                 : gfx::Rect{area.x0 + at, area.y0, area.x0 + at + line_width,
                             area.y1},
         i % 2 == 0 ? surface.dark : surface.light);
  }
}

}  // namespace xfcelook::details
