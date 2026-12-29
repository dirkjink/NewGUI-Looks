// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libqtcurvelook/private/qtcurve_drawing.hpp>

#include <libqtcurvelook/private/qtcurve_colors.hpp>
#include <libqtcurvelook/private/qtcurve_control_look.hpp>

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

namespace qtcurvelook::details {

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
  constexpr float half = 0.5F;
  return {.panel = panel,
          .button = get(ColorRole::control_background),
          .text = get(ColorRole::panel_text),
          .base = get(ColorRole::document_background),
          .accent = get(ColorRole::list_selected_background),
          .dark = panel.g < half};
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

void draw_fading_line(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const gfx::Color& color) {
  const gfx::Color none = color.with_alpha(0);
  constexpr float middle = 0.5F;
  const bool level = rect.width() >= rect.height();
  fill(canvas, rect,
       gfx::Paint{.gradient = gfx::LinearGradient{
                      .p0 = {rect.x0, rect.y0},
                      .p1 = level ? gfx::Point{rect.x1, rect.y0}
                                  : gfx::Point{rect.x0, rect.y1},
                      .stops = {{{.offset = 0, .color = none},
                                 {.offset = middle, .color = color},
                                 {.offset = 1, .color = none}}},
                      .count = 3}});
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

gfx::Paint face_paint(const gfx::Rect& rect, const Face& face, Border side) {
  const gfx::Point end = side == Border::left ? gfx::Point{rect.x1, rect.y0}
                                              : gfx::Point{rect.x0, rect.y1};
  return {.gradient =
              gfx::LinearGradient{.p0 = {rect.x0, rect.y0},
                                  .p1 = end,
                                  .stops = {{{.offset = 0, .color = face.start},
                                             {.offset = 1, .color = face.end}}},
                                  .count = 2}};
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

void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const Skin& skin,
              Border side, BorderFlags borders, float radius) {
  fill_round(canvas, rect, radii_of(borders, radius), {.color = skin.line});
  rect = inset_sides(rect, line_width, borders);
  const gfx::Radii inner =
      radii_of(borders, std::max(0.0F, radius - line_width));
  gfx::Rect surface = rect;
  if (skin.light.a > 0) {
    fill_round(canvas, rect, inner, {.color = skin.light});
    surface = inset_sides(rect, line_width,
                          borders & (BorderFlags(Border::left) | Border::top));
  }
  if (has_area(surface)) {
    fill_round(canvas, surface, inner, face_paint(surface, skin.face, side));
  }
}

void draw_relief(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                 Relief relief, BorderFlags borders, float radius) {
  if (relief == Relief::glowing) {
    constexpr float part = 0.65F;
    draw_ring(canvas, inset_sides(rect, -line_width, borders),
              shade(theme.accent, factor::glow).with_alpha(part), borders,
              radius + line_width);
    return;
  }
  // the same box again, a pixel away
  const auto copy = [&](float by, BorderFlags sides, float light) {
    if (borders.has(Border::left) && borders.has(Border::right)) {
      fill_round(canvas, rect.offset_by_copy(by, by), radii_of(borders, radius),
                 {.color = shade(theme.panel, light)});
    } else {
      // a box that goes on in another one has them above and below only
      gfx::Rect outside = inset_sides(rect, -line_width, borders & sides);
      draw_lines(canvas, outside, shade(theme.panel, light), borders & sides);
    }
  };
  const BorderFlags near = BorderFlags(Border::left) | Border::top;
  const BorderFlags far = BorderFlags(Border::right) | Border::bottom;
  if (relief == Relief::sunk) {
    copy(-line_width, near, factor::shadow);
    copy(line_width, far, factor::below);
  } else {
    copy(line_width, far, factor::shadow);
  }
}

void draw_hollow(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                 const gfx::Color& floor, BorderFlags borders, float radius) {
  constexpr float far_part = 0.36F;
  // fainter on the floor of a disabled one, which has the window's color
  const float shadow_part = floor == theme.panel ? 0.2F : 0.3F;
  const gfx::Color line = theme.line();
  const BorderFlags far = BorderFlags(Border::right) | Border::bottom;
  const BorderFlags near = BorderFlags(Border::left) | Border::top;
  // the line is dark at the left and above, faint at the other two sides
  const gfx::Radii radii = radii_of(borders, radius);
  fill_round(canvas, rect, radii,
             {.color = over(line.with_alpha(far_part), theme.panel)});
  fill_round(canvas, inset_sides(rect, line_width, borders & far), radii,
             {.color = line});
  rect = inset_sides(rect, line_width, borders);
  // and has a shadow beside its dark part
  const gfx::Radii inner =
      radii_of(borders, std::max(0.0F, radius - line_width));
  fill_round(canvas, rect, inner,
             {.color = over(line.with_alpha(shadow_part), floor)});
  fill_round(canvas, inset_sides(rect, line_width, borders & near), inner,
             {.color = floor});
}

void draw_ring(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, BorderFlags borders, float radius) {
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (!has_area(rect) || !has_area(inner)) {
    return;
  }
  canvas.fill_ring(
      {.rect = rect, .radii = radii_of(borders, radius)},
      {.rect = inner,
       .radii = radii_of(borders, std::max(0.0F, radius - line_width))},
      {.color = color});
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float unit) {
  constexpr gfx::Size size{7, 5};
  const bool upright =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  if (!has_area(rect) || !(unit > 0)) {
    return;
  }
  // where there is less room it is smaller
  const float width = upright ? size.w : size.h;
  const float height = upright ? size.h : size.w;
  const float part =
      std::min({unit, rect.width() / width, rect.height() / height});
  if (!(part * size.h >= 1) || !std::isfinite(part)) {
    return;
  }
  const gfx::Rect box = box_in(rect, {width * part, height * part});
  // whether it points up or to the left, away from how the points are given
  const bool back = direction == ArrowDirection::up ||
                    direction == ArrowDirection::left ||
                    direction == ArrowDirection::left_up ||
                    direction == ArrowDirection::left_down;
  const auto point = [&](gfx::Point at) {
    const float along = back ? size.h - at.y : at.y;
    return upright
               ? gfx::Point{box.x0 + (at.x * part), box.y0 + (along * part)}
               : gfx::Point{box.x0 + (along * part), box.y0 + (at.x * part)};
  };
  // one half of an angle that points down, and the other one
  constexpr auto half = std::to_array<gfx::Point>(
      {{0.0F, 0.0F}, {1.7F, 0.0F}, {3.5F, 1.8F}, {3.5F, 5.0F}, {0.0F, 1.5F}});
  for (const bool other : {false, true}) {
    std::array<gfx::Point, half.size()> points{};
    std::ranges::transform(half, points.begin(), [&](gfx::Point at) {
      return point({other ? size.w - at.x : at.x, at.y});
    });
    // its steps are whole pixels, as in the original
    canvas.fill_convex_polygon(points, {.color = color, .antialias = false});
  }
}

void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  constexpr float units = 15;
  const float unit = std::min(box.width(), box.height()) / units;
  if (!has_area(box) || !(unit > 0) || !std::isfinite(unit)) {
    return;
  }
  // the short stroke down to the right, and the long one up from its end
  constexpr auto short_stroke = std::to_array<gfx::Point>(
      {{3.0F, 5.4F}, {5.1F, 5.2F}, {7.0F, 8.3F}, {6.2F, 11.6F}});
  constexpr auto long_stroke = std::to_array<gfx::Point>({{10.0F, 3.0F},
                                                          {12.2F, 3.0F},
                                                          {7.0F, 11.6F},
                                                          {6.2F, 11.6F},
                                                          {6.2F, 8.6F}});
  const auto draw = [&](auto points) {
    for (gfx::Point& point : points) {
      point = {box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
    }
    canvas.fill_convex_polygon(points, {.color = color});
  };
  draw(short_stroke);
  draw(long_stroke);
}

void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, layout::Orientation orientation) {
  constexpr float step = 3;
  constexpr float length = 5;
  constexpr float least = 13;
  const bool level = orientation == layout::Orientation::horizontal;
  if (!has_area(rect) || (level ? rect.width() : rect.height()) < least) {
    return;
  }
  const gfx::Rect middle = box_in(rect, level ? gfx::Size{line_width, length}
                                              : gfx::Size{length, line_width});
  for (const float by : {-step, 0.0F, step}) {
    fill(canvas, middle.offset_by_copy(level ? by : 0, level ? 0 : by), color);
  }
}

}  // namespace qtcurvelook::details
