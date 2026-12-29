// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libhumanlook/private/human_drawing.hpp>

#include <libhumanlook/private/human_colors.hpp>
#include <libhumanlook/private/human_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/path.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace humanlook::details {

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
                    palette.get(ColorRole::status_bar),
                    palette.get(ColorRole::list_selected_background),
                    palette.get(ColorRole::window_tab));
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

Gloss gloss_of(const gfx::Color& color, const std::array<float, 4>& factors) {
  return {.top = shade(color, factors[0]),
          .above = shade(color, factors[1]),
          .below = shade(color, factors[2]),
          .bottom = shade(color, factors[3])};
}

gfx::Paint glossy(const gfx::Rect& rect, const Gloss& gloss,
                  layout::Orientation orientation, float middle) {
  // on whole pixels, the odd one above
  const float length = orientation == layout::Orientation::horizontal
                           ? rect.height()
                           : rect.width();
  const float at =
      length > 0 ? std::min(std::ceil(length * middle) / length, 1.0F) : middle;
  return {.gradient = gfx::LinearGradient{
              .p0 = {rect.x0, rect.y0},
              .p1 = orientation == layout::Orientation::horizontal
                        ? gfx::Point{rect.x0, rect.y1}
                        : gfx::Point{rect.x1, rect.y0},
              .stops = {{{.offset = 0, .color = gloss.top},
                         {.offset = at, .color = gloss.above},
                         {.offset = at, .color = gloss.below},
                         {.offset = 1, .color = gloss.bottom}}},
              .count = 4}};
}

void fill_round(gfx::Canvas& canvas, const gfx::Rect& rect, float radius,
                const gfx::Paint& paint, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  const auto at = [&](Border end, Border side) {
    return borders.has(end) && borders.has(side) ? radius : 0;
  };
  canvas.fill_rrect(
      gfx::RRect{.rect = rect,
                 .radii = {.tl = at(Border::top, Border::left),
                           .tr = at(Border::top, Border::right),
                           .br = at(Border::bottom, Border::right),
                           .bl = at(Border::bottom, Border::left)}},
      paint);
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, float radius,
              const gfx::Paint& face, const gfx::Paint& line,
              BorderFlags borders) {
  fill_round(canvas, rect, radius, line, borders);
  fill_round(canvas, inset_sides(rect, line_width, borders),
             std::max(radius - line_width, 0.0F), face, borders);
}

void draw_relief(gfx::Canvas& canvas, const Theme& theme, const gfx::Rect& rect,
                 Relief relief, float radius, BorderFlags borders) {
  if (relief == Relief::flat || !has_area(rect)) {
    return;
  }
  // where the control has no side it goes on beyond the rectangle
  canvas.save();
  canvas.clip_rect(rect);
  const gfx::Rect place = inset_sides(rect, margin, borders);
  constexpr float below = 0.1F;
  constexpr float above = 0.04F;
  constexpr float light = 0.5F;
  switch (relief) {
    case Relief::raised:
      fill_round(canvas, place.offset_by_copy(0, margin), radius,
                 {.color = shadow(below)}, borders);
      break;
    case Relief::sunk:
      fill_round(canvas, place.offset_by_copy(0, -margin), radius,
                 {.color = shadow(above)}, borders);
      fill_round(canvas, place.offset_by_copy(0, margin), radius,
                 {.color = gleam(theme, light)}, borders);
      break;
    default:
      fill_round(canvas, rect, radius + margin,
                 {.color = shade(theme.accent, factor::glow)}, borders);
      if (borders.has(Border::bottom)) {
        fill(canvas,
             gfx::Rect{place.x0 + radius, rect.y1 - margin, place.x1 - radius,
                       rect.y1},
             shadow(below));
      }
      break;
  }
  canvas.restore();
}

void draw_rail(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& line) {
  gfx::Rect level = inset_sides(
      rect, line_width, BorderFlags(Border::left) | BorderFlags(Border::right));
  draw_lines(canvas, level, line, BorderFlags(Border::top) | Border::bottom);
  gfx::Rect upright = inset_sides(
      rect, line_width, BorderFlags(Border::top) | BorderFlags(Border::bottom));
  draw_lines(canvas, upright, line, BorderFlags(Border::left) | Border::right);
}

void draw_etched_lines(gfx::Canvas& canvas, const Theme& theme, gfx::Rect& rect,
                       BorderFlags borders) {
  constexpr float dark = 0.2F;
  constexpr float light = 0.8F;
  // at every side the light one lies to the lower right
  const gfx::Rect place = rect;
  constexpr BorderFlags all = ngui::look::all_borders;
  gfx::Rect lit = borders == all
                      ? gfx::Rect{place.x0 + line_width, place.y0 + line_width,
                                  place.x1, place.y1}
                      : inset_sides(place, line_width, borders);
  draw_lines(canvas, lit, gleam(theme, light), borders);
  gfx::Rect cut = borders == all
                      ? gfx::Rect{place.x0, place.y0, place.x1 - line_width,
                                  place.y1 - line_width}
                      : place;
  draw_lines(canvas, cut, shadow(dark), borders);
  rect = inset_sides(place, 2 * line_width, borders);
}

void draw_thumb(gfx::Canvas& canvas, const Theme& theme, const gfx::Rect& rect,
                ControlStateFlags flags, layout::Orientation orientation,
                float radius, float end) {
  if (!has_area(rect)) {
    return;
  }
  const bool level = orientation == layout::Orientation::horizontal;
  const bool off = flags.has(ControlState::disabled);
  const bool hot =
      !off && flags.has_any(ControlState::hover | ControlState::clicked |
                            ControlState::activated);
  const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  // it is lit from above, or from the left
  const auto lit = [&](const gfx::Color& color, float from, float to) {
    return gradient(inside, shade(color, from), shade(color, to), orientation);
  };
  gfx::Paint face = lit(theme.paper, 1.06F, 0.99F);
  if (off) {
    face = {.color = theme.paper};
  } else if (hot) {
    face = lit(theme.accent, 1.55F, 1.1F);
  }
  draw_box(
      canvas, rect, radius, face,
      {.color = shade(theme.paper, off ? factor::off_line : factor::line)});
  const float length = level ? inside.width() : inside.height();
  // two ends, their lines and at least as much between them
  const float ends = 2 * (end + line_width);
  if (length <= 2 * ends) {
    return;
  }
  const gfx::Rect middle = level ? inside.inset_by_copy(end + line_width, 0)
                                 : inside.inset_by_copy(0, end + line_width);
  gfx::Rect beside =
      level ? inside.inset_by_copy(end, 0) : inside.inset_by_copy(0, end);
  if (off) {
    fill(canvas, middle, theme.paper);
  } else {
    fill(canvas, middle,
         lit(theme.paper, hot ? 1.06F : 1.045F, hot ? 0.94F : 0.915F));
  }
  constexpr float cut = 0.14F;
  draw_lines(canvas, beside, shadow(cut),
             level ? BorderFlags(Border::left) | Border::right
                   : BorderFlags(Border::top) | Border::bottom);
  constexpr int along = 6;
  constexpr int across = 3;
  constexpr float thumb_dots = 0.17F;
  draw_dots(canvas, theme, middle, across, level ? across : along, thumb_dots);
}

void draw_dots(gfx::Canvas& canvas, const Theme& theme, const gfx::Rect& rect,
               int columns, int rows, float dark) {
  if (!has_area(rect)) {
    return;
  }
  // a dark pixel, light ones at its right and below it, and one between dots
  constexpr float period = 3;
  const auto fitting = [](float room, int wanted) {
    return static_cast<int>(
        std::min(std::floor((room + 1) / period), static_cast<float>(wanted)));
  };
  const int across = fitting(rect.width(), columns);
  const int down = fitting(rect.height(), rows);
  if (across <= 0 || down <= 0) {
    return;
  }
  const gfx::Size size{(static_cast<float>(across) * period) - 1,
                       (static_cast<float>(down) * period) - 1};
  gfx::Rect area = box_in(rect, size);
  // half a pixel goes to the lower or right side across the direction in which
  // the thumb moves, as measured
  if (rect.width() > rect.height()) {
    area.y0 = rect.y0 + std::ceil((rect.height() - size.h) / 2);
  } else {
    area.x0 = rect.x0 + std::ceil((rect.width() - size.w) / 2);
  }
  constexpr float light = 0.8F;
  const gfx::Color lit = gleam(theme, light);
  const gfx::Color cut = shadow(theme.dark ? 2 * dark : dark);
  for (int row = 0; row < down; row++) {
    for (int column = 0; column < across; column++) {
      const float x = area.x0 + (static_cast<float>(column) * period);
      const float y = area.y0 + (static_cast<float>(row) * period);
      fill(canvas, gfx::Rect{x, y, x + 1, y + 1}, cut);
      fill(canvas, gfx::Rect{x + 1, y, x + 2, y + 1}, lit);
      fill(canvas, gfx::Rect{x, y + 1, x + 2, y + 2}, lit);
    }
  }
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
  const float base = std::min(side, upright ? rect.width() : rect.height());
  const float depth = std::floor((base + 1) / 2);
  const gfx::Rect box =
      box_in(rect, upright ? gfx::Size{base, depth} : gfx::Size{depth, base});
  if (has_area(box)) {
    canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
  }
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  constexpr float measured = 14;
  const float unit = std::min(box.width(), box.height()) / measured;
  // fitted to the measured coverage of the pixels
  constexpr auto outline = std::to_array<gfx::Point>({{2.9F, 6.9F},
                                                      {3.5F, 6.1F},
                                                      {4.4F, 5.5F},
                                                      {5.2F, 6},
                                                      {6.5F, 7.4F},
                                                      {7.4F, 6.4F},
                                                      {8.7F, 4},
                                                      {10.2F, 1.6F},
                                                      {11.6F, 0.2F},
                                                      {12.8F, 0.3F},
                                                      {10.8F, 2.9F},
                                                      {9.6F, 5.2F},
                                                      {8.5F, 8.2F},
                                                      {8, 10.2F},
                                                      {7.3F, 10.7F},
                                                      {6.8F, 10.2F},
                                                      {5.2F, 8.6F}});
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

}  // namespace humanlook::details
