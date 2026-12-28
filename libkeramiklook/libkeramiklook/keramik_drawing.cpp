// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkeramiklook/private/keramik_drawing.hpp>

#include <libkeramiklook/private/keramik_colors.hpp>
#include <libkeramiklook/private/keramik_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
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
#include <cstddef>
#include <cstdint>
#include <utility>

namespace keramiklook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The size of the font the sizes were measured with.
constexpr float theme_font_size = 12;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
}

Theme theme_of(const Palette& palette) {
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  const auto get = [&](ColorRole role) {
    return over(palette.get(role), panel);
  };
  return {.panel = panel,
          .text = get(ColorRole::panel_text),
          .base = get(ColorRole::document_background),
          .button = get(ColorRole::control_background),
          .accent = get(ColorRole::menu_selected_background)};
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

gfx::Rect box_in(const gfx::Rect& rect, gfx::Size size, bool whole) {
  const float width = std::min(size.w, rect.width());
  const float height = std::min(size.h, rect.height());
  const auto half = [whole](float room) {
    return whole ? std::floor(room / 2) : room / 2;
  };
  const float x = rect.x0 + half(rect.width() - width);
  const float y = rect.y0 + half(rect.height() - height);
  return {x, y, x + width, y + height};
}

gfx::Rect inset_sides(const gfx::Rect& rect, float by, BorderFlags borders) {
  return {rect.x0 + (borders.has(Border::left) ? by : 0),
          rect.y0 + (borders.has(Border::top) ? by : 0),
          rect.x1 - (borders.has(Border::right) ? by : 0),
          rect.y1 - (borders.has(Border::bottom) ? by : 0)};
}

void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders, float thickness) {
  const gfx::Rect inner = inset_sides(rect, thickness, borders);
  if (has_area(rect)) {
    // the horizontal lines from side to side, the vertical ones between
    // them, so that no pixel is drawn twice
    const float top = std::min(inner.y0, rect.y1);
    const float bottom = std::max(inner.y1, top);
    fill(canvas, {rect.x0, rect.y0, rect.x1, top}, color);
    fill(canvas, {rect.x0, bottom, rect.x1, rect.y1}, color);
    const float left = std::min(inner.x0, rect.x1);
    fill(canvas, {rect.x0, top, left, bottom}, color);
    fill(canvas, {std::max(inner.x1, left), top, rect.x1, bottom}, color);
  }
  rect = inner;
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, paint);
  }
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  fill(canvas, rect, gfx::Paint{.color = color});
}

gfx::Radii radii_of(BorderFlags borders, float radius) {
  const auto corner = [&](Border one, Border other) {
    return borders.has(one) && borders.has(other) ? radius : 0;
  };
  return {.tl = corner(Border::top, Border::left),
          .tr = corner(Border::top, Border::right),
          .br = corner(Border::bottom, Border::right),
          .bl = corner(Border::bottom, Border::left)};
}

void fill_round(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Radii& radii, const gfx::Paint& paint) {
  if (has_area(rect)) {
    canvas.fill_rrect({.rect = rect, .radii = radii}, paint);
  }
}

void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& line,
              const gfx::Paint& inside, BorderFlags borders, float radius) {
  fill_round(canvas, rect, radii_of(borders, radius), {.color = line});
  rect = inset_sides(rect, line_width, borders);
  fill_round(canvas, rect,
             radii_of(borders, std::max(0.0F, radius - line_width)), inside);
}

gfx::Rect strip_of(const gfx::Rect& rect, Border side, float from, float to) {
  gfx::Rect strip = rect;
  switch (side) {
    case Border::top:
      strip.y0 = std::min(rect.y0 + from, rect.y1);
      strip.y1 = std::min(rect.y0 + to, rect.y1);
      break;
    case Border::bottom:
      strip.y0 = std::max(rect.y1 - to, rect.y0);
      strip.y1 = std::max(rect.y1 - from, rect.y0);
      break;
    case Border::left:
      strip.x0 = std::min(rect.x0 + from, rect.x1);
      strip.x1 = std::min(rect.x0 + to, rect.x1);
      break;
    case Border::right:
      strip.x0 = std::max(rect.x1 - to, rect.x0);
      strip.x1 = std::max(rect.x1 - from, rect.x0);
      break;
  }
  return strip;
}

namespace {

bool is_level(Border side) {
  return side == Border::top || side == Border::bottom;
}

// Up to four colors from \a side of \a rect to the other one.
gfx::Paint gradient(const gfx::Rect& rect, Border side,
                    const std::array<gfx::GradientStop, 4>& stops,
                    std::uint8_t count) {
  gfx::Point from{rect.x0, rect.y0};
  gfx::Point to = is_level(side) ? gfx::Point{rect.x0, rect.y1}
                                 : gfx::Point{rect.x1, rect.y0};
  if (side == Border::bottom || side == Border::right) {
    std::swap(from, to);
  }
  return {.gradient = gfx::LinearGradient{
              .p0 = from, .p1 = to, .stops = stops, .count = count}};
}

// The hollows along the ends of something raised in \a rect: black, less of it
// at the lit side.
void draw_hollows(gfx::Canvas& canvas, const gfx::Rect& rect, Border lit,
                  BorderFlags borders) {
  constexpr std::array dark{0.045F, 0.12F, 0.16F, 0.12F, 0.035F};
  constexpr float smallest = 4 * static_cast<float>(dark.size());
  const bool level = is_level(lit);
  if ((level ? rect.width() : rect.height()) < smallest) {
    return;
  }
  constexpr float full = 0.3F;
  float at = 0;
  for (const float part : dark) {
    const gfx::Paint paint =
        gradient(rect, lit,
                 {{{.offset = 0, .color = hex(0x000000, 0)},
                   {.offset = full, .color = hex(0x000000, part)},
                   {.offset = 1, .color = hex(0x000000, part)}}},
                 3);
    for (const Border end : {level ? Border::left : Border::top,
                             level ? Border::right : Border::bottom}) {
      if (borders.has(end)) {
        fill(canvas, strip_of(rect, end, at, at + line_width), paint);
      }
    }
    at += line_width;
  }
}

}  // namespace

void draw_shine(gfx::Canvas& canvas, const gfx::Rect& rect, const Glaze& glaze,
                const Shine& shine, Border side, const gfx::Radii& radii) {
  if (!has_area(rect)) {
    return;
  }
  const float length = is_level(side) ? rect.height() : rect.width();
  // the four lines need a middle between them
  constexpr float smallest = 6;
  const float lines = length < smallest ? 0 : 2 * line_width;
  const gfx::Rect middle = strip_of(rect, side, lines, length - lines);
  std::array<gfx::GradientStop, 4> stops{};
  std::ranges::transform(shine.middle, stops.begin(), [&](const Stop& stop) {
    return gfx::GradientStop{.offset = stop.at,
                             .color = toned(glaze, stop.tone)};
  });
  // every part is a strip of the same round shape
  const auto draw = [&](const gfx::Rect& part, const gfx::Paint& paint) {
    canvas.save();
    canvas.clip_rect(part);
    fill_round(canvas, rect, radii, paint);
    canvas.restore();
  };
  draw(middle, gradient(middle, side, stops, 4));
  if (!(lines > 0)) {
    return;
  }
  const auto line = [&](float from, const Tone& tone) {
    draw(strip_of(rect, side, from, from + line_width),
         {.color = toned(glaze, tone)});
  };
  line(0, shine.first[0]);
  line(line_width, shine.first[1]);
  line(length - (2 * line_width), shine.last[0]);
  line(length - line_width, shine.last[1]);
}

gfx::Rect body_of(const gfx::Rect& rect, BorderFlags borders) {
  return {rect.x0, rect.y0,
          rect.x1 - (borders.has(Border::right) ? shadow_size : 0),
          rect.y1 - (borders.has(Border::bottom) ? shadow_size : 0)};
}

void draw_raised(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& panel,
                 const Raised& raised, BorderFlags borders) {
  const gfx::Rect body = body_of(rect, borders);
  rect = inset_sides(body, line_width, borders & ~BorderFlags(raised.side));
  if (!has_area(body)) {
    return;
  }
  const gfx::Radii outer = radii_of(borders, raised.radius);
  // the shadow, paler further away
  constexpr float near = 0.775F;
  constexpr float far = 0.925F;
  if (raised.shadow > line_width) {
    fill_round(canvas, body.offset_by_copy(shadow_size, shadow_size), outer,
               {.color = times(panel, far)});
  }
  if (raised.shadow > 0) {
    fill_round(
        canvas, body.offset_by_copy(line_width, line_width), outer,
        {.color = times(panel, raised.shadow > line_width ? near : far)});
  }
  // the lines at the ends get darker away from the light
  constexpr float bright = 0.97F;
  constexpr float middle = 0.475F;
  constexpr float place = 0.42F;
  fill_round(
      canvas, body, outer,
      gradient(
          body, raised.side,
          {{{.offset = 0, .color = times(raised.glaze.color, bright)},
            {.offset = place, .color = times(raised.glaze.color, middle)},
            {.offset = 1, .color = times(raised.glaze.color, raised.line)}}},
          3));
  draw_shine(canvas, rect, raised.glaze, raised.shine, raised.side,
             radii_of(borders, std::max(0.0F, raised.radius - line_width)));
  if (raised.hollows) {
    draw_hollows(canvas, rect, raised.side, borders);
  }
}

void draw_sunken_lines(gfx::Canvas& canvas, gfx::Rect& rect,
                       const gfx::Color& above, const gfx::Color& below,
                       BorderFlags borders) {
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (has_area(rect) && has_area(inner)) {
    const auto side = [&](Border at, const gfx::Rect& part,
                          const gfx::Color& color) {
      if (borders.has(at)) {
        fill(canvas, part, color);
      }
    };
    side(Border::top, {inner.x0, rect.y0, inner.x1, inner.y0}, above);
    side(Border::left, {rect.x0, inner.y0, inner.x0, inner.y1}, above);
    side(Border::bottom, {inner.x0, inner.y1, inner.x1, rect.y1}, below);
    side(Border::right, {inner.x1, inner.y0, rect.x1, inner.y1}, below);
  }
  rect = inner;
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
    fill(canvas, {x, y, x + line_width, y + line_width}, color);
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

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                float depth) {
  if (!has_area(rect)) {
    return;
  }
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const bool across =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  // where there is less room it is smaller
  const float high = std::min({depth, upright ? rect.width() / 2 : rect.width(),
                               across ? rect.height() / 2 : rect.height()});
  if (!(high >= 1) || !std::isfinite(high)) {
    return;
  }
  const gfx::Rect box = box_in(
      rect, {upright ? 2 * high : high, across ? 2 * high : high}, false);
  const gfx::Point middle{(box.x0 + box.x1) / 2, (box.y0 + box.y1) / 2};
  std::array<gfx::Point, 3> points{gfx::Point{box.x0, box.y0},
                                   gfx::Point{box.x1, box.y0},
                                   gfx::Point{box.x1, box.y1}};
  switch (direction) {
    case ArrowDirection::up:
      points = {gfx::Point{middle.x, box.y0}, gfx::Point{box.x1, box.y1},
                gfx::Point{box.x0, box.y1}};
      break;
    case ArrowDirection::down:
      points = {gfx::Point{box.x0, box.y0}, gfx::Point{box.x1, box.y0},
                gfx::Point{middle.x, box.y1}};
      break;
    case ArrowDirection::left:
      points = {gfx::Point{box.x1, box.y0}, gfx::Point{box.x1, box.y1},
                gfx::Point{box.x0, middle.y}};
      break;
    case ArrowDirection::right:
      points = {gfx::Point{box.x0, box.y0}, gfx::Point{box.x1, middle.y},
                gfx::Point{box.x0, box.y1}};
      break;
    case ArrowDirection::left_up:
      points[2] = {box.x0, box.y1};
      break;
    case ArrowDirection::right_up:
      break;
    case ArrowDirection::right_down:
      points[0] = {box.x0, box.y1};
      break;
    case ArrowDirection::left_down:
      points[1] = {box.x0, box.y1};
      break;
  }
  canvas.fill_convex_polygon(points, {.color = color});
}

void draw_stem_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                     ArrowDirection direction, const gfx::Color& color,
                     float unit) {
  constexpr float wide = 9;
  constexpr float high = 8;
  const bool aside =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  const gfx::Size size = aside ? gfx::Size{high * unit, wide * unit}
                               : gfx::Size{wide * unit, high * unit};
  if (!has_area(rect) || !(unit > 0) || rect.width() < size.w ||
      rect.height() < size.h) {
    return;
  }
  const gfx::Rect box = box_in(rect, size);
  // from the tip, whole rows of pixels: four of the head and the stem
  constexpr auto rows = std::to_array<gfx::Rect>(
      {{3, 0, 6, 1}, {2, 1, 7, 2}, {1, 2, 8, 3}, {0, 3, 9, 4}, {2, 4, 7, 8}});
  const bool turned =
      direction != ArrowDirection::up && direction != ArrowDirection::left;
  for (const gfx::Rect& row : rows) {
    const float y0 = turned ? high - row.y1 : row.y0;
    const float y1 = turned ? high - row.y0 : row.y1;
    const gfx::Rect part = aside ? gfx::Rect{y0, row.x0, y1, row.x1}
                                 : gfx::Rect{row.x0, y0, row.x1, y1};
    fill(canvas,
         {box.x0 + (part.x0 * unit), box.y0 + (part.y0 * unit),
          box.x0 + (part.x1 * unit), box.y0 + (part.y1 * unit)},
         color);
  }
}

namespace {

// Fills convex polygons given in units from \a origin.
template <std::size_t Points, std::size_t Count>
void fill_strokes(
    gfx::Canvas& canvas, const gfx::Point& origin, float unit,
    const std::array<std::array<gfx::Point, Points>, Count>& strokes,
    const gfx::Color& color) {
  if (!(unit > 0) || !std::isfinite(unit)) {
    return;
  }
  for (std::array<gfx::Point, Points> stroke : strokes) {
    for (gfx::Point& point : stroke) {
      point = {origin.x + (point.x * unit), origin.y + (point.y * unit)};
    }
    canvas.fill_convex_polygon(stroke, {.color = color});
  }
}

}  // namespace

void draw_check(gfx::Canvas& canvas, const gfx::Point& origin, float unit,
                const gfx::Color& color) {
  // two strokes from corner to corner, 8 units long and wide
  constexpr std::array<std::array<gfx::Point, 6>, 2> strokes{
      {{{{4, 4}, {5.5F, 4}, {12, 10.5F}, {12, 12}, {10.5F, 12}, {4, 5.5F}}},
       {{{12, 4}, {10.5F, 4}, {4, 10.5F}, {4, 12}, {5.5F, 12}, {12, 5.5F}}}}};
  fill_strokes(canvas, origin, unit, strokes, color);
}

void draw_tick(gfx::Canvas& canvas, const gfx::Point& origin, float unit,
               const gfx::Color& color) {
  // a short stroke down and a long one up
  constexpr std::array<std::array<gfx::Point, 4>, 2> strokes{
      {{{{0, 2}, {1.5F, 2}, {4, 5}, {3, 7}}},
       {{{2.5F, 5.5F}, {7, 0}, {8, 1.5F}, {3, 7}}}}};
  fill_strokes(canvas, origin, unit, strokes, color);
}

}  // namespace keramiklook::details
