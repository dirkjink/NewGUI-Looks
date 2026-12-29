// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcruxlook/private/crux_drawing.hpp>

#include <libcruxlook/private/crux_colors.hpp>
#include <libcruxlook/private/crux_control_look.hpp>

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
#include <cstddef>
#include <cstdint>

namespace cruxlook::details {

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
                    palette.get(ColorRole::status_bar));
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

gfx::Color line_color_of(const Theme& theme, ControlStateFlags flags) {
  constexpr std::uint8_t off = 0x64;
  return flags.has(ControlState::disabled) ? metal(theme, off) : shadow(1);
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
                    const gfx::Color& to, layout::Orientation orientation) {
  return {
      .gradient = gfx::LinearGradient{
          .p0 = {rect.x0, rect.y0},
          .p1 = orientation == layout::Orientation::horizontal
                    ? gfx::Point{rect.x0, rect.y1}
                    : gfx::Point{rect.x1, rect.y0},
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

gfx::Paint slanting(const gfx::Rect& area, const gfx::Color& from,
                    const gfx::Color& to) {
  return {
      .gradient = gfx::LinearGradient{
          .p0 = {area.x0, area.y0},
          .p1 = {area.x1, area.y1},
          .stops = {{{.offset = 0, .color = from}, {.offset = 1, .color = to}}},
          .count = 2}};
}

void draw_rail(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& line, BorderFlags borders) {
  gfx::Rect level = inset_sides(rect, line_width, borders & left_and_right);
  draw_lines(canvas, level, line, borders & top_and_bottom);
  gfx::Rect upright = inset_sides(rect, line_width, borders & top_and_bottom);
  draw_lines(canvas, upright, line, borders & left_and_right);
}

void draw_plate(gfx::Canvas& canvas, const Theme& theme, const gfx::Rect& rect,
                const Plate& plate, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect inside = rect;
  const float second = plate.second != 0 ? line_width : 0;
  const gfx::Rect face = inset_sides(inset_sides(rect, line_width, borders),
                                     second, borders & upper);
  fill(canvas, rect, metal(theme, plate.from));
  if (has_area(face)) {
    fill(canvas, face,
         gradient(face, metal(theme, plate.from), metal(theme, plate.to)));
  }
  draw_lines(canvas, inside, metal(theme, plate.shade), borders & lower);
  draw_lines(canvas, inside, metal(theme, plate.light), borders & upper);
  if (second > 0) {
    draw_lines(canvas, inside, metal(theme, plate.second), borders & upper);
  }
}

void draw_colored_bar(gfx::Canvas& canvas, const gfx::Color& color,
                      const gfx::Rect& rect, const Tones& tones,
                      layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  const bool level = orientation == layout::Orientation::horizontal;
  fill(canvas, rect,
       gradient(rect, tone(color, tones.from), tone(color, tones.to),
                orientation));
  gfx::Rect edge = rect;
  draw_lines(canvas, edge, tone(color, tones.dark),
             level ? Border::bottom : Border::right);
  draw_lines(canvas, edge, tone(color, tones.light),
             level ? Border::top : Border::left);
}

void draw_tube(gfx::Canvas& canvas, const Theme& theme, const gfx::Rect& rect,
               ControlStateFlags flags, layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  const bool level = orientation == layout::Orientation::horizontal;
  // three lines of shadow, the last one weaker
  constexpr std::uint8_t near = 0x9E;
  constexpr std::uint8_t far = 0xC7;
  const auto below = [&](float from, float to) {
    return level ? gfx::Rect{rect.x0 + line_width, rect.y1 + from,
                             rect.x1 - line_width, rect.y1 + to}
                 : gfx::Rect{rect.x1 + from, rect.y0 + line_width, rect.x1 + to,
                             rect.y1 - line_width};
  };
  fill(canvas, below(0, 2), metal(theme, near));
  fill(canvas, below(2, 3), metal(theme, far));
  draw_rail(canvas, rect, line_color_of(theme, flags));
  const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  if (!has_area(inside)) {
    return;
  }
  // bands with sharp edges: white at a third, dark at the lower or right edge
  constexpr auto bands =
      std::to_array<std::uint8_t>({0xDE, 0xFF, 0xFF, 0xDE, 0xAD, 0xAD, 0x7C});
  const float depth = (level ? inside.height() : inside.width()) /
                      static_cast<float>(bands.size());
  float from = 0;
  for (std::size_t i = 0; i < bands.size(); i++) {
    const float to = std::round(static_cast<float>(i + 1) * depth);
    fill(
        canvas,
        level
            ? gfx::Rect{inside.x0, inside.y0 + from, inside.x1, inside.y0 + to}
            : gfx::Rect{inside.x0 + from, inside.y0, inside.x0 + to, inside.y1},
        metal(theme, bands.at(i)));
    from = to;
  }
}

void draw_etched_lines(gfx::Canvas& canvas, const Theme& theme, gfx::Rect& rect,
                       BorderFlags borders) {
  constexpr std::uint8_t dark = 0x9B;
  constexpr std::uint8_t light = 0xFF;
  // at every side the light one lies to the lower right
  const gfx::Rect place = rect;
  constexpr BorderFlags all = ngui::look::all_borders;
  gfx::Rect lit = borders == all
                      ? gfx::Rect{place.x0 + line_width, place.y0 + line_width,
                                  place.x1, place.y1}
                      : inset_sides(place, line_width, borders);
  draw_lines(canvas, lit, metal(theme, light), borders);
  gfx::Rect cut = borders == all
                      ? gfx::Rect{place.x0, place.y0, place.x1 - line_width,
                                  place.y1 - line_width}
                      : place;
  draw_lines(canvas, cut, metal(theme, dark), borders);
  rect = inset_sides(place, 2 * line_width, borders);
}

namespace {

bool is_diagonal(ArrowDirection direction) {
  return direction != ArrowDirection::up && direction != ArrowDirection::down &&
         direction != ArrowDirection::left &&
         direction != ArrowDirection::right;
}

}  // namespace

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side,
                float depth) {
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
  const float base = std::min(side, upright ? rect.width() : rect.height());
  const float tall = depth > 0 ? depth : std::floor((base + 1) / 2);
  const gfx::Rect box =
      box_in(rect, upright ? gfx::Size{base, tall} : gfx::Size{tall, base});
  if (has_area(box)) {
    canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
  }
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  constexpr float measured = 12;
  const float unit = std::min(box.width(), box.height()) / measured;
  // two strokes at a right angle, each three pixels wide
  constexpr auto outline = std::to_array<gfx::Point>(
      {{2, 5.5F}, {3.5F, 4}, {5.5F, 6}, {9.5F, 2}, {11, 3.5F}, {5.5F, 9}});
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

}  // namespace cruxlook::details
