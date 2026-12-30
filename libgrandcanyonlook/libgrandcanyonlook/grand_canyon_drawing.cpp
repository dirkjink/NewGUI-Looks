// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgrandcanyonlook/private/grand_canyon_drawing.hpp>

#include <libgrandcanyonlook/private/grand_canyon_colors.hpp>
#include <libgrandcanyonlook/private/grand_canyon_control_look.hpp>

#include <liblookcommon/drawing.hpp>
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
#include <span>
#include <string_view>

namespace grandcanyonlook::details {

using lookcommon::is_diagonal;
using lookcommon::triangle_in;
using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The font size the lengths of the look are for.
constexpr float base_font_size = 12;

}  // namespace

float scale_of(const text::TextSystem& text) {
  return text.font_size(text::FontRole::plain) / base_font_size;
}

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * scale_of(text));
}

Theme theme_of(const Palette& palette) {
  return make_theme(palette.get(ColorRole::panel_background),
                    palette.get(ColorRole::status_bar));
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face) {
  constexpr float least = 2;
  if (!has_area(rect) || rect.height() < least) {
    fill(canvas, rect, face.colors.front());
    return;
  }
  // the first and the last row have the first and the last color
  constexpr float half = 0.5F;
  gfx::LinearGradient made{.p0 = {rect.x0, rect.y0 + half},
                           .p1 = {rect.x0, rect.y1 - half},
                           .stops = {},
                           .count = Face::count};
  for (std::size_t i = 0; i < Face::count; i++) {
    made.stops.at(i) = {.offset = face.offsets.at(i),
                        .color = face.colors.at(i)};
  }
  canvas.fill_rect(rect, {.gradient = made});
}

namespace {

// How round the corners are.
constexpr float corner_radius = 6;

// Fills \a rect without \a first pixels above and at the left and \a last ones
// below and at the right; the corners get less round as it gets smaller.
void fill_ring(gfx::Canvas& canvas, const gfx::Rect& rect, float first,
               float last, const gfx::Paint& paint) {
  const gfx::Rect inside{rect.x0 + first, rect.y0 + first, rect.x1 - last,
                         rect.y1 - last};
  if (!has_area(inside)) {
    return;
  }
  const float half = std::min(inside.width(), inside.height()) / 2;
  const float whole = std::min(rect.width(), rect.height()) / 2;
  const float radius =
      std::max(1.0F, std::min(corner_radius, whole) - std::min(first, last));
  canvas.fill_rrect(
      {.rect = inside, .radii = gfx::Radii::uniform(std::min(radius, half))},
      paint);
}

// Calls \a draw with \a rect, longer at the sides that are not in \a borders,
// and shows only what lies in \a rect.
template <typename Draw>
void draw_open(gfx::Canvas& canvas, const gfx::Rect& rect, BorderFlags borders,
               const Draw& draw) {
  if (!has_area(rect)) {
    return;
  }
  if (borders == ngui::look::all_borders) {
    draw(rect);
    return;
  }
  canvas.save();
  canvas.clip_rect(rect);
  draw(inset_sides(rect, -2 * corner_radius,
                   ngui::look::all_borders & ~borders));
  canvas.restore();
}

}  // namespace

void draw_shell(gfx::Canvas& canvas, const gfx::Rect& rect, const Shell& shell,
                BorderFlags borders) {
  draw_open(canvas, rect, borders, [&](const gfx::Rect& whole) {
    struct Ring {
      float first = 0;
      float last = 0;
      gfx::Color color{};
    };
    const std::array rings{Ring{.first = 0, .last = 0, .color = shell.last},
                           Ring{.first = 0, .last = 1, .color = shell.line},
                           Ring{.first = 1, .last = 1, .color = shell.lower[0]},
                           Ring{.first = 1, .last = 2, .color = shell.upper[0]},
                           Ring{.first = 2, .last = 2, .color = shell.lower[1]},
                           Ring{.first = 2, .last = 3, .color = shell.upper[1]},
                           Ring{.first = 3, .last = 3, .color = shell.lower[2]},
                           Ring{.first = 3, .last = 4, .color = shell.upper[2]},
                           Ring{.first = 4, .last = 4, .color = shell.lower[3]},
                           Ring{.first = 4, .last = 5, .color = shell.upper[2]},
                           Ring{.first = 4, .last = 6, .color = shell.middle}};
    for (const Ring& ring : rings) {
      fill_ring(canvas, whole, ring.first, ring.last, {.color = ring.color});
    }
    // the spot of light
    constexpr float least = 11;
    if (std::min(whole.width(), whole.height()) < least) {
      return;
    }
    const float x = whole.x0 + 3;
    const float y = whole.y0 + 3;
    fill(canvas, {x, y, x + 3, y + 2}, shell.glow);
    fill(canvas, {x, y + 2, x + 2, y + 3}, shell.glow);
    fill(canvas, {x, y, x + 2, y + 2}, shell.glint);
  });
}

void draw_outline(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const Theme& theme, const gfx::Color& inside,
                  BorderFlags borders) {
  draw_open(canvas, rect, borders, [&](const gfx::Rect& whole) {
    fill_ring(canvas, whole, 0, 0, {.color = theme.rim});
    fill_ring(canvas, whole, 1, 1, {.color = theme.rim_light});
    fill_ring(canvas, whole, 1, 2, {.color = inside});
  });
}

void draw_lane(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
               layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Point end = orientation == layout::Orientation::horizontal
                             ? gfx::Point{rect.x1, rect.y0}
                             : gfx::Point{rect.x0, rect.y1};
  // \a color from \a start on, and from there to the end \a other
  const auto along = [&](const gfx::Color& color, float start,
                         const gfx::Color& other) {
    return gfx::Paint{.gradient = gfx::LinearGradient{
                          .p0 = {rect.x0, rect.y0},
                          .p1 = end,
                          .stops = {{{.offset = 0, .color = color},
                                     {.offset = start, .color = color},
                                     {.offset = 1, .color = other}}},
                          .count = 3}};
  };
  constexpr float shadow_end = 0.6F;
  constexpr float gleam_start = 0.45F;
  // how deep the two reach, and how much of them each step takes away
  constexpr float depth = 4;
  constexpr float some = 0.3F;
  constexpr float half = 0.5F;
  fill_ring(canvas, rect, 0, 0,
            along(theme.moss, shadow_end, theme.moss.with_alpha(0)));
  fill_ring(canvas, rect, depth - 2, 0,
            {.color = theme.paper.with_alpha(some)});
  fill_ring(canvas, rect, depth - 1, 0,
            {.color = theme.paper.with_alpha(half)});
  fill_ring(canvas, rect, depth, 0, {.color = theme.paper});
  fill_ring(canvas, rect, depth, 0,
            along(theme.gleam.with_alpha(0), gleam_start, theme.gleam));
  fill_ring(canvas, rect, depth, depth - 1,
            {.color = theme.paper.with_alpha(half)});
  fill_ring(canvas, rect, depth, depth, {.color = theme.paper});
}

void draw_relief(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                 bool sunken, BorderFlags borders) {
  constexpr BorderFlags first = BorderFlags(Border::left) | Border::top;
  constexpr BorderFlags last = BorderFlags(Border::right) | Border::bottom;
  const auto draw = [&](const gfx::Color& upper, const gfx::Color& lower) {
    gfx::Rect edge = rect;
    draw_lines(canvas, edge, lower, borders & last);
    edge = rect;
    draw_lines(canvas, edge, upper, borders & first);
    rect = inset_sides(rect, line_width, borders);
  };
  if (sunken) {
    draw(theme.shade, theme.light);
    draw(theme.edge, theme.paper);
  } else {
    draw(theme.light, theme.edge);
    draw(theme.paper, theme.shade);
  }
}

namespace {

// The arrows on the buttons of a scroll bar; '#' has the color, a digit so many
// tenths of it.
constexpr auto left_rows = std::to_array<std::string_view>(
    {"....5", "..5##", "5####", "#####", "5####", "..5##", "....5"});
constexpr auto right_rows = std::to_array<std::string_view>(
    {"5....", "##5..", "####5", "#####", "####5", "##5..", "5...."});
constexpr auto up_rows = std::to_array<std::string_view>(
    {"..5#5..", "..###..", ".5###5.", ".#####.", "5#####5"});
constexpr auto down_rows = std::to_array<std::string_view>(
    {"5#####5", ".#####.", ".5###5.", "..###..", "..5#5.."});
// The larger one of titles of columns
constexpr auto wide_down_rows = std::to_array<std::string_view>(
    {"#########", ".#######.", "..#####..", "...###...", "....#...."});
constexpr auto wide_up_rows = std::to_array<std::string_view>(
    {"....#....", "...###...", "..#####..", ".#######.", "#########"});
constexpr auto tick_rows = std::to_array<std::string_view>(
    {"....##", "....##", "...##.", "##.##.", "####..", ".###..", "..#..."});
constexpr auto star_rows = std::to_array<std::string_view>(
    {"....#....", "....#....", "...4#4...", "..4###4..", "#########",
     "..4###4..", "...4#4...", "....#....", "....#...."});
constexpr auto plus_rows = std::to_array<std::string_view>(
    {"..##..", "..##..", "######", "######", "..##..", "..##.."});
constexpr auto minus_rows =
    std::to_array<std::string_view>({"######", "######"});
constexpr auto open_rows = std::to_array<std::string_view>(
    {"#########", ".#ooooo#.", "..#ooo#..", "...#o#...", "....#...."});
constexpr auto closed_rows = std::to_array<std::string_view>(
    {"#....", "##...", "#o#..", "#oo#.", "#ooo#", "#oo#.", "#o#..", "##...",
     "#...."});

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

}  // namespace

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                float scale) {
  if (!is_diagonal(direction)) {
    if (has_area(rect)) {
      draw_sign(canvas, rect, arrow_rows(direction), color, scale);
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

void draw_sign(gfx::Canvas& canvas, const gfx::Rect& rect,
               std::span<const std::string_view> rows, const gfx::Color& color,
               float scale) {
  const gfx::Rect place = middle_of(rect, rows, scale);
  draw_pattern(canvas, place, rows, '#', color);
  constexpr float parts = 10;
  for (char part = '1'; part <= '9'; part++) {
    draw_pattern(
        canvas, place, rows, part,
        color.with_alpha(color.a * static_cast<float>(part - '0') / parts));
  }
}

void draw_double_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                       const gfx::Color& color, float scale) {
  constexpr auto rows = std::to_array<std::string_view>(
      {"...#...", "..5#5..", "..###..", ".5###5.", ".#####.", "5#####5",
       ".......", ".......", "5#####5", ".#####.", ".5###5.", "..###..",
       "..5#5..", "...#..."});
  if (has_area(rect)) {
    draw_sign(canvas, rect, rows, color, scale);
  }
}

void draw_wide_arrow(gfx::Canvas& canvas, const gfx::Rect& rect, bool up,
                     const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_sign(canvas, rect, up ? wide_up_rows : wide_down_rows, color, scale);
  }
}

void draw_tick(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_sign(canvas, rect, tick_rows, color, scale);
  }
}

void draw_star(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_sign(canvas, rect, star_rows, color, scale);
  }
}

void draw_plus_minus(gfx::Canvas& canvas, const gfx::Rect& rect, bool plus,
                     const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    const std::span<const std::string_view> rows =
        plus ? std::span<const std::string_view>(plus_rows)
             : std::span<const std::string_view>(minus_rows);
    draw_sign(canvas, rect, rows, color, scale);
  }
}

void draw_latch(gfx::Canvas& canvas, const gfx::Rect& rect, bool expanded,
                const gfx::Color& line, const gfx::Color& inside, float scale) {
  if (!has_area(rect)) {
    return;
  }
  const std::span<const std::string_view> rows =
      expanded ? std::span<const std::string_view>(open_rows)
               : std::span<const std::string_view>(closed_rows);
  const gfx::Rect place = middle_of(rect, rows, scale);
  draw_pattern(canvas, place, rows, 'o', inside);
  draw_pattern(canvas, place, rows, '#', line);
}

}  // namespace grandcanyonlook::details
