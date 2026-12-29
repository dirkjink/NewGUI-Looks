// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaftersteplook/private/afterstep_drawing.hpp>

#include <libaftersteplook/private/afterstep_colors.hpp>
#include <libaftersteplook/private/afterstep_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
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
#include <span>
#include <string_view>

namespace aftersteplook::details {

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

float scale_of(const text::TextSystem& text) {
  return text.font_size(text::FontRole::plain) / base_font_size;
}

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * scale_of(text));
}

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
}

float line_height(const text::TextSystem& text) {
  const text::FontHeight height = text.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading);
}

Theme theme_of(const Palette& palette) {
  return make_theme(palette.get(ColorRole::panel_background));
}

namespace {

// The edges of a surface, from the color in its middle.
constexpr float high_edge = 1.2F;
constexpr float low_edge = 0.5F;

Face make_face(const gfx::Color& color, float from, float to) {
  return {.from = shade(color, from),
          .to = shade(color, to),
          .high = shade(color, high_edge),
          .low = shade(color, low_edge)};
}

}  // namespace

Face title_face(const gfx::Color& color) {
  constexpr float from = 0.5F;
  constexpr float to = 1.5F;
  return make_face(color, from, to);
}

Face bar_face(const gfx::Color& color) {
  Face face = title_face(color);
  face.fading = {0.0625F, 0.19F, 0.25F};
  return face;
}

Face menu_face(const gfx::Color& color) {
  constexpr float from = 0.594F;
  constexpr float to = 1.403F;
  Face face = make_face(color, from, to);
  face.level = true;
  return face;
}

Face chosen_face(const gfx::Color& color) {
  // to black; on a light accent the text is black
  constexpr float light_end = 0.75F;
  const float to = is_light(color) ? light_end : 0;
  Face face = make_face(color, 1, to);
  face.level = true;
  // its edges are those of the color between the ends; the bright one is gray
  const gfx::Color middle = mix(face.from, face.to, 0.5F);
  const float bright_edge =
      std::min(high_edge * std::max({middle.r, middle.g, middle.b}), 1.0F);
  face.high = {bright_edge, bright_edge, bright_edge, color.a};
  face.low = shade(middle, low_edge);
  return face;
}

Face pressed_face(const gfx::Color& color) {
  constexpr float to = 1.48F;
  Face face = make_face(color, 1, to);
  face.level = true;
  face.raised = false;
  return face;
}

Face plain_face(const gfx::Color& color) { return make_face(color, 1, 1); }

Accent accent_of(const Palette& palette) {
  return {.color = palette.get(ColorRole::menu_selected_background),
          .text = palette.get(ColorRole::window_text)};
}

gfx::Color mark_color_of(const Palette& palette) {
  return mark_on(theme_of(palette), accent_of(palette).color);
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

namespace {

gfx::Paint gradient(const gfx::Rect& rect, const Face& face) {
  // the first pixel has the first color itself
  constexpr float half = 0.5F;
  const gfx::Point start{rect.x0 + half, rect.y0 + half};
  gfx::Point way{rect.width(), 0};
  if (!face.level) {
    // half of the way is that along the one side, half that along the other:
    // lines of one color run from the left lower to the right upper corner
    const float ratio = rect.width() / rect.height();
    way = {2 * rect.width() / (1 + (ratio * ratio)),
           2 * rect.height() / (1 + (1 / (ratio * ratio)))};
  }
  return {.gradient =
              gfx::LinearGradient{.p0 = start,
                                  .p1 = {start.x + way.x, start.y + way.y},
                                  .stops = {{{.offset = 0, .color = face.from},
                                             {.offset = 1, .color = face.to}}},
                                  .count = 2}};
}

// The bright edge of a surface: two rows above and a column at the left with
// one between it and the surface.
void draw_bright_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const Face& face, bool small) {
  constexpr float half = 0.5F;
  constexpr float corner = 1.2F;
  constexpr float far_corner = 1.13F;
  const auto [x0, y0, x1, y1] = rect;
  const gfx::Color brightest = shade(face.high, corner);
  const gfx::Color brighter = shade(face.high, far_corner);
  fill(canvas, {x0, y0, x1, y0 + 1}, face.high);
  fill(canvas, {x0, y0 + 1, x0 + 1, y1}, face.high);
  fill(canvas, {x0, y0, x0 + 1, y0 + 1}, brightest);
  if (!small) {
    fill(canvas, {x0 + 1, y0 + 1, x1 - 1, y0 + 2}, face.high);
    // towards the dark edge there is less of it
    constexpr float little = 0.1F;
    constexpr float more = 0.33F;
    const auto high = [&face](float part) {
      return face.high.with_alpha(face.high.a * part);
    };
    fill(canvas, {x0 + 1, y0 + 2, x0 + 2, y1 - 4}, high(half));
    fill(canvas, {x0 + 1, y1 - 3, x0 + 2, y1 - 2}, high(little));
    fill(canvas, {x0 + 1, y1 - 2, x0 + 2, y1 - 1}, high(more));
    fill(canvas, {x0 + 1, y0 + 1, x0 + 2, y0 + 2}, brightest);
    fill(canvas, {x1 - 1, y0, x1, y0 + 2}, brighter);
    fill(canvas, {x0 + 1, y1 - 1, x0 + 2, y1}, brighter);
  }
}

// The dark edge of a surface: one row below and one column at the right, and
// what lies between them and the surface.
void draw_dark_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                    const Face& face, bool small) {
  constexpr float quarter = 0.25F;
  constexpr float eighth = 0.125F;
  constexpr float corner = 0.5F;
  const auto low = [&face](float part) {
    return face.low.with_alpha(face.low.a * part);
  };
  const auto [x0, y0, x1, y1] = rect;
  if (!small) {
    const auto [third, second, first] = face.fading;
    fill(canvas, {x0 + 1, y1 - 4, x1 - 3, y1 - 3}, low(third));
    fill(canvas, {x0 + 2, y1 - 3, x1 - 3, y1 - 2}, low(second));
    fill(canvas, {x0 + 2, y1 - 2, x1 - 2, y1 - 1}, low(first));
    fill(canvas, {x1 - 3, y0 + 2, x1 - 2, y1 - 1}, low(eighth));
    fill(canvas, {x1 - 2, y0 + 2, x1 - 1, y1 - 1}, low(quarter));
  }
  fill(canvas, {x0 + 1, y1 - 1, x1, y1}, face.low);
  fill(canvas, {x1 - 1, y0 + 1, x1, y1 - 1}, face.low);
  if (!small) {
    fill(canvas, {x1 - 2, y1 - 1, x1 - 1, y1}, shade(face.low, corner));
  }
}

}  // namespace

void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face) {
  if (!has_area(rect)) {
    return;
  }
  fill(canvas, rect, gradient(rect, face));
  constexpr float room = 4;
  if (face.raised && std::min(rect.width(), rect.height()) >= room) {
    // a surface that is too small has only the outermost pixels
    constexpr float smallest = 7;
    const bool small = std::min(rect.width(), rect.height()) < smallest;
    draw_dark_edge(canvas, rect, face, small);
    draw_bright_edge(canvas, rect, face, small);
  }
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

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
              BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, line, borders);
  draw_face(canvas, inside, face);
}

namespace {

constexpr auto left_rows = std::to_array<std::string_view>(
    {"....#", "...##", "..###", ".####", "#####", ".####", "..###", "...##",
     "....#"});
constexpr auto right_rows = std::to_array<std::string_view>(
    {"#....", "##...", "###..", "####.", "#####", "####.", "###..", "##...",
     "#...."});
constexpr auto up_rows = std::to_array<std::string_view>(
    {"....#....", "...###...", "..#####..", ".#######.", "#########"});
constexpr auto down_rows = std::to_array<std::string_view>(
    {"#########", ".#######.", "..#####..", "...###...", "....#...."});
// two dots, white with a black edge at the left and above
constexpr auto dot_rows =
    std::to_array<std::string_view>({"##W.##W", "#WW.#WW"});

std::span<const std::string_view> arrow_rows(ArrowDirection direction) {
  switch (direction) {
    case ArrowDirection::left:
      return left_rows;
    case ArrowDirection::right:
      return right_rows;
    case ArrowDirection::up:
      return up_rows;
    default:
      return down_rows;
  }
}

// The place of a pattern in the middle of \a rect, scaled to whole pixels.
gfx::Rect middle_of(const gfx::Rect& rect,
                    std::span<const std::string_view> rows, float scale) {
  return box_in(rect,
                {std::round(static_cast<float>(rows.front().size()) * scale),
                 std::round(static_cast<float>(rows.size()) * scale)});
}

bool is_diagonal(ArrowDirection direction) {
  return direction != ArrowDirection::up && direction != ArrowDirection::down &&
         direction != ArrowDirection::left &&
         direction != ArrowDirection::right;
}

}  // namespace

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                float scale) {
  if (!is_diagonal(direction)) {
    if (has_area(rect)) {
      const std::span<const std::string_view> rows = arrow_rows(direction);
      draw_pattern(canvas, middle_of(rect, rows, scale), rows, '#', color);
    }
    return;
  }
  constexpr float corner = 6;
  const float side = std::round(corner * scale);
  if (!has_area(rect)) {
    return;
  }
  if (const gfx::Rect box = box_in(rect, {side, side}); has_area(box)) {
    canvas.fill_convex_polygon(triangle_in(box, direction), {.color = color});
  }
}

void draw_dots(gfx::Canvas& canvas, const gfx::Rect& rect, float scale) {
  if (has_area(rect)) {
    const gfx::Rect place = middle_of(rect, dot_rows, scale);
    draw_pattern(canvas, place, dot_rows, '#', hex(0x000000));
    draw_pattern(canvas, place, dot_rows, 'W', hex(0xFFFFFF));
  }
}

void draw_pattern(gfx::Canvas& canvas, const gfx::Rect& rect,
                  std::span<const std::string_view> rows, char wanted,
                  const gfx::Color& color) {
  if (!has_area(rect) || rows.empty() || rows.front().empty()) {
    return;
  }
  // each cell begins and ends on a whole pixel, so that no line gets lost
  const auto place = [](float start, float size, std::size_t index,
                        std::size_t count) {
    return start + std::round(size * static_cast<float>(index) /
                              static_cast<float>(count));
  };
  for (std::size_t row = 0; row < rows.size(); row++) {
    const std::string_view cells = rows[row];
    const float top = place(rect.y0, rect.height(), row, rows.size());
    const float bottom = place(rect.y0, rect.height(), row + 1, rows.size());
    std::size_t from = cells.find(wanted);
    while (from != std::string_view::npos) {
      const std::size_t to =
          std::min(cells.find_first_not_of(wanted, from), cells.size());
      fill(canvas,
           gfx::Rect{place(rect.x0, rect.width(), from, cells.size()), top,
                     place(rect.x0, rect.width(), to, cells.size()), bottom},
           color);
      from = cells.find(wanted, to);
    }
  }
}

}  // namespace aftersteplook::details
