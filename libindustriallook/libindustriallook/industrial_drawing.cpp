// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libindustriallook/private/industrial_drawing.hpp>

#include <libindustriallook/private/industrial_colors.hpp>
#include <libindustriallook/private/industrial_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/path.hpp>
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
#include <cstdint>

namespace industriallook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The font size the lengths of the look are for.
constexpr float base_font_size = 12;

using Triangle = std::array<gfx::Point, 3>;

// A triangle in \a box: its tip, then the ends of its base, against the sense
// of the clock for an arrow up.
Triangle triangle_in(const gfx::Rect& box, ArrowDirection direction) {
  const float x = (box.x0 + box.x1) / 2;
  const float y = (box.y0 + box.y1) / 2;
  const gfx::Point left_top{box.x0, box.y0};
  const gfx::Point right_top{box.x1, box.y0};
  const gfx::Point right_bottom{box.x1, box.y1};
  const gfx::Point left_bottom{box.x0, box.y1};
  switch (direction) {
    case ArrowDirection::left:
      return {{{box.x0, y}, right_bottom, right_top}};
    case ArrowDirection::right:
      return {{{box.x1, y}, left_top, left_bottom}};
    case ArrowDirection::up:
      return {{{x, box.y0}, left_bottom, right_bottom}};
    case ArrowDirection::down:
      return {{{x, box.y1}, right_top, left_top}};
    case ArrowDirection::left_up:
      return {{left_top, left_bottom, right_top}};
    case ArrowDirection::right_up:
      return {{right_top, left_top, right_bottom}};
    case ArrowDirection::right_down:
      return {{right_bottom, right_top, left_bottom}};
    case ArrowDirection::left_down:
      return {{left_bottom, right_bottom, left_top}};
  }
  return {{{x, box.y0}, left_bottom, right_bottom}};
}

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    base_font_size);
}

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
}

float line_height(const text::TextSystem& text) {
  const text::FontHeight height = text.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading);
}

Theme theme_of(const Palette& palette) {
  return make_theme(palette.get(ColorRole::panel_background),
                    palette.get(ColorRole::list_selected_background));
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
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

gfx::Rect box_in(const gfx::Rect& rect, gfx::Size size) {
  const float width = std::min(size.w, rect.width());
  const float height = std::min(size.h, rect.height());
  const float x = rect.x0 + std::floor((rect.width() - width) / 2);
  const float y = rect.y0 + std::floor((rect.height() - height) / 2);
  return {x, y, x + width, y + height};
}

gfx::Rect inset_sides(const gfx::Rect& rect, float by, BorderFlags borders) {
  return {rect.x0 + (borders.has(Border::left) ? by : 0),
          rect.y0 + (borders.has(Border::top) ? by : 0),
          rect.x1 - (borders.has(Border::right) ? by : 0),
          rect.y1 - (borders.has(Border::bottom) ? by : 0)};
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, {.color = color});
  }
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, paint);
  }
}

gfx::Paint gradient(const gfx::Rect& rect, const gfx::Color& from,
                    const gfx::Color& to) {
  return {
      .gradient = gfx::LinearGradient{
          .p0 = {rect.x0, rect.y0},
          .p1 = {rect.x0, rect.y1},
          .stops = {{{.offset = 0, .color = from}, {.offset = 1, .color = to}}},
          .count = 2}};
}

void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders, float width) {
  const gfx::Rect inner = inset_sides(rect, width, borders);
  if (has_area(rect)) {
    const float across = std::min(width, rect.width());
    const float down = std::min(width, rect.height());
    // the horizontal lines from side to side, the vertical ones between them
    if (borders.has(Border::top)) {
      fill(canvas, {rect.x0, rect.y0, rect.x1, rect.y0 + down}, color);
    }
    if (borders.has(Border::bottom)) {
      fill(canvas, {rect.x0, rect.y1 - down, rect.x1, rect.y1}, color);
    }
    if (borders.has(Border::left)) {
      fill(canvas, {rect.x0, inner.y0, rect.x0 + across, inner.y1}, color);
    }
    if (borders.has(Border::right)) {
      fill(canvas, {rect.x1 - across, inner.y0, rect.x1, inner.y1}, color);
    }
  }
  rect = inner;
}

namespace {

// The corners of \a rect both of whose sides are in \a borders, as draw(corner,
// the ways into the rectangle).
template <typename Draw>
void for_corners(const gfx::Rect& rect, BorderFlags borders, const Draw& draw) {
  for (const Border side : {Border::left, Border::right}) {
    for (const Border end : {Border::top, Border::bottom}) {
      if (borders.has(side) && borders.has(end)) {
        const bool left = side == Border::left;
        const bool top = end == Border::top;
        draw(gfx::Point{left ? rect.x0 : rect.x1, top ? rect.y0 : rect.y1},
             gfx::Point{left ? 1.0F : -1.0F, top ? 1.0F : -1.0F});
      }
    }
  }
}

// The pixel \a x and \a y from a corner, in the direction \a way.
gfx::Rect pixel_from(const gfx::Point& corner, const gfx::Point& way, float x,
                     float y) {
  const float left = corner.x + (way.x * x) - (way.x < 0 ? line_width : 0);
  const float top = corner.y + (way.y * y) - (way.y < 0 ? line_width : 0);
  return {left, top, left + line_width, top + line_width};
}

// The lines of \a rect, which end \a cut before each corner.
void draw_sides(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& color, BorderFlags borders, float cut) {
  const auto from = [&](Border side) { return borders.has(side) ? cut : 0; };
  const float left = rect.x0 + from(Border::left);
  const float right = rect.x1 - from(Border::right);
  const float top = rect.y0 + from(Border::top);
  const float bottom = rect.y1 - from(Border::bottom);
  if (borders.has(Border::top)) {
    fill(canvas, gfx::Rect{left, rect.y0, right, rect.y0 + line_width}, color);
  }
  if (borders.has(Border::bottom)) {
    fill(canvas, gfx::Rect{left, rect.y1 - line_width, right, rect.y1}, color);
  }
  if (borders.has(Border::left)) {
    fill(canvas, gfx::Rect{rect.x0, top, rect.x0 + line_width, bottom}, color);
  }
  if (borders.has(Border::right)) {
    fill(canvas, gfx::Rect{rect.x1 - line_width, top, rect.x1, bottom}, color);
  }
}

// Whether there is room for two cut corners beside each other.
bool has_corners(const gfx::Rect& rect) {
  constexpr float least = 4;
  return has_area(rect) && rect.width() >= least && rect.height() >= least;
}

// The rows and columns of a shade, from the edge of \a rect inwards, each
// shorter than the one before.
template <typename Parts>
void draw_steps(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& face, const Parts& parts, float strength,
                float corner) {
  const float room = std::min(rect.width(), rect.height()) / 2;
  float at = 0;
  for (const float each : parts) {
    if (at + 1 > room) {
      break;
    }
    const gfx::Color color = tone(face, each * strength);
    const float right = rect.x1 - at;
    const float bottom = rect.y1 - at;
    const float start = at + 2;
    // a pixel in the corner belongs to the line
    const float missing = at < corner ? corner : 0;
    fill(canvas,
         gfx::Rect{rect.x0 + start, bottom - line_width, right - missing,
                   bottom},
         color);
    fill(canvas,
         gfx::Rect{right - line_width, rect.y0 + start, right,
                   bottom - line_width},
         color);
    at += line_width;
  }
}

}  // namespace

void draw_outline(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color, BorderFlags borders) {
  if (!has_corners(rect)) {
    gfx::Rect line = rect;
    draw_lines(canvas, line, color, borders);
    return;
  }
  constexpr float cut = 2;
  constexpr float half = 0.5F;
  draw_sides(canvas, rect, color, borders, cut);
  for_corners(rect, borders, [&](const gfx::Point& corner, const auto& way) {
    const gfx::Color faint = color.with_alpha(color.a * half);
    fill(canvas, pixel_from(corner, way, 1, 0), faint);
    fill(canvas, pixel_from(corner, way, 0, 1), faint);
    fill(canvas, pixel_from(corner, way, 1, 1), color);
  });
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const gfx::Color& face, const gfx::Color& line,
              BorderFlags borders) {
  if (has_area(rect)) {
    fill(canvas, inset_sides(rect, line_width, borders), face);
    if (has_corners(rect)) {
      // the line fades into the surface, not into what lies behind
      for_corners(rect, borders,
                  [&](const gfx::Point& corner, const gfx::Point& way) {
                    fill(canvas, pixel_from(corner, way, 1, 0), face);
                    fill(canvas, pixel_from(corner, way, 0, 1), face);
                  });
    }
    draw_outline(canvas, rect, line, borders);
  }
}

void draw_rail(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& face, const gfx::Color& line) {
  if (has_area(rect)) {
    fill(canvas, inset_sides(rect, line_width, ngui::look::all_borders), face);
    draw_sides(canvas, rect, line, ngui::look::all_borders,
               has_corners(rect) ? line_width : 0);
  }
}

void draw_shade(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& face, float strength) {
  // beside a pixel of the surface
  constexpr std::array<float, 6> parts{0.0366F, 0.0325F, 0.0244F,
                                       0.0163F, 0.008F,  0.004F};
  const gfx::Rect inside = rect.inset_by_copy(2 * line_width, 2 * line_width);
  if (has_corners(inside)) {
    draw_steps(canvas, {inside.x0 - 1, inside.y0 - 1, inside.x1, inside.y1},
               face, parts, strength, 0);
  }
}

void draw_sunk_shade(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const gfx::Color& face) {
  constexpr std::array<float, 5> below{0.037F, 0.032F, 0.028F, 0.018F, 0.005F};
  constexpr float first = 0.138F;
  constexpr float second = 0.065F;
  gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  if (!has_corners(inside)) {
    return;
  }
  draw_steps(canvas, inside, face, below, 1, line_width);
  constexpr BorderFlags upper = BorderFlags(Border::left) | Border::top;
  // the corners belong to the line
  const gfx::Color dark = tone(face, first);
  fill(canvas,
       gfx::Rect{inside.x0 + line_width, inside.y0, inside.x1 - line_width,
                 inside.y0 + line_width},
       dark);
  fill(canvas,
       gfx::Rect{inside.x0, inside.y0 + line_width, inside.x0 + line_width,
                 inside.y1 - line_width},
       dark);
  inside = inset_sides(inside, line_width, upper);
  inside.x1 -= line_width;
  inside.y1 -= line_width;
  draw_lines(canvas, inside, tone(face, second), upper);
}

void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color) {
  // a view's size is not bounded, a screen's is
  constexpr float longest = 8192;
  constexpr float period = 2 * line_width;
  if (!has_area(rect) || rect.width() < period || rect.height() < period) {
    return;
  }
  const auto dots = [&](float length) {
    return static_cast<std::int32_t>(
        std::ceil(std::floor(std::min(length, longest)) / period));
  };
  const std::int32_t across = dots(rect.width());
  const std::int32_t down = dots(rect.height() - line_width);
  const auto dot = [&](float x, float y) {
    fill(canvas, gfx::Rect{x, y, x + line_width, y + line_width}, color);
  };
  for (std::int32_t i = 0; i < across; i++) {
    const float x = rect.x0 + (static_cast<float>(i) * period);
    dot(x, rect.y0);
    dot(x, rect.y1 - line_width);
  }
  // the first ones are those of the line above
  for (std::int32_t i = 1; i < down; i++) {
    const float y = rect.y0 + (static_cast<float>(i) * period);
    dot(rect.x0, y);
    dot(rect.x1 - line_width, y);
  }
}

void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& dot, const gfx::Color& around,
               layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  const bool upright = orientation == layout::Orientation::vertical;
  constexpr float period = 4;
  constexpr float most = 5;
  constexpr float across_size = 7;
  // the edges of the thumb stay free
  constexpr float room = 10;
  const float length = upright ? rect.height() : rect.width();
  const float depth = upright ? rect.width() : rect.height();
  const float fitting = std::min(std::floor((length - room) / period), most);
  if (fitting < 2 || depth < across_size) {
    return;
  }
  const int count = static_cast<int>(fitting);
  const float run = (static_cast<float>(count - 1) * period) + 3;
  const gfx::Rect area = box_in(rect, upright ? gfx::Size{across_size, run}
                                              : gfx::Size{run, across_size});
  // a pixel \a along the grip and \a across it
  const auto pixel = [&](float along, float across, const gfx::Color& color) {
    const float x = area.x0 + (upright ? across : along);
    const float y = area.y0 + (upright ? along : across);
    fill(canvas, gfx::Rect{x, y, x + line_width, y + line_width}, color);
  };
  for (int row = 0; row < 3; row++) {
    const bool between = row == 1;
    const float across = 1 + (2 * static_cast<float>(row));
    for (int i = 0; i < (between ? count - 1 : count); i++) {
      const float along =
          (static_cast<float>(i) * period) + (between ? 3.0F : 1.0F);
      pixel(along, across, dot);
      pixel(along - 1, across, around);
      pixel(along + 1, across, around);
      pixel(along, across - 1, around);
      pixel(along, across + 1, around);
    }
  }
}

namespace {

bool is_diagonal(ArrowDirection direction) {
  return direction != ArrowDirection::up && direction != ArrowDirection::down &&
         direction != ArrowDirection::left &&
         direction != ArrowDirection::right;
}

}  // namespace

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

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  constexpr float measured = 13;
  const float unit = std::min(box.width(), box.height()) / measured;
  // fitted to the measured coverage of the pixels
  constexpr auto outline = std::to_array<gfx::Point>({{2.1F, 6.3F},
                                                      {4, 5.1F},
                                                      {5.9F, 7.2F},
                                                      {7.2F, 4.7F},
                                                      {10, 2},
                                                      {11, 1.9F},
                                                      {8.5F, 5.3F},
                                                      {7.7F, 7.2F},
                                                      {7.1F, 9.3F},
                                                      {5.8F, 10},
                                                      {5.4F, 9}});
  gfx::Path mark;
  for (const gfx::Point& point : outline) {
    const gfx::Point at{box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
    if (mark.is_empty()) {
      mark.move_to(at);
    } else {
      mark.line_to(at);
    }
  }
  mark.close();
  canvas.fill_path(mark, {.color = color});
}

}  // namespace industriallook::details
