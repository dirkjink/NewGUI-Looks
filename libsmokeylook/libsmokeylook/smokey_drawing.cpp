// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsmokeylook/private/smokey_drawing.hpp>

#include <libsmokeylook/private/smokey_colors.hpp>
#include <libsmokeylook/private/smokey_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <string_view>

namespace smokeylook::details {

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

namespace {

// The colors of \a face over \a rect. The first and the last row or column have
// the first and the last color.
gfx::Paint gradient(const gfx::Rect& rect, const Face& face) {
  constexpr float half = 0.5F;
  gfx::Point start{rect.x0, rect.y0 + half};
  gfx::Point end{rect.x0, rect.y1 - half};
  if (face.flow == Flow::right) {
    start = {rect.x0 + half, rect.y0};
    end = {rect.x1 - half, rect.y0};
  } else if (face.flow == Flow::corner) {
    // half of the way is across, half down, whatever the shape
    const float across = half / rect.width();
    const float down = half / rect.height();
    const float square = (across * across) + (down * down);
    start = {rect.x0, rect.y0};
    end = {rect.x0 + (across / square), rect.y0 + (down / square)};
  }
  gfx::LinearGradient made{
      .p0 = start, .p1 = end, .stops = {}, .count = Face::count};
  for (std::size_t i = 0; i < Face::count; i++) {
    made.stops.at(i) = {.offset = face.offsets.at(i),
                        .color = face.colors.at(i)};
  }
  return {.gradient = made};
}

// Whether there is room for a gradient over \a rect.
bool has_way(const gfx::Rect& rect, Flow flow) {
  constexpr float least = 2;
  switch (flow) {
    case Flow::down:
      return rect.height() >= least;
    case Flow::right:
      return rect.width() >= least;
    case Flow::corner:
      return true;
  }
  return true;
}

// \a color at the left end of \a rect, none of it at the right end.
void draw_fading(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& left, const gfx::Color& right) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, {.gradient = gfx::LinearGradient{
                                .p0 = {rect.x0, rect.y0},
                                .p1 = {rect.x1, rect.y0},
                                .stops = {{{.offset = 0, .color = left},
                                           {.offset = 1, .color = right}}},
                                .count = 2}});
  }
}

// Every fourth row of \a rect from the one numbered \a first on.
void draw_rows(gfx::Canvas& canvas, const gfx::Rect& rect, int first,
               const gfx::Color& color) {
  // more rows than that are on no screen
  constexpr float most = 8192;
  constexpr int step = 4;
  const auto rows = static_cast<int>(std::min(rect.height(), most));
  for (int row = first; row < rows; row += step) {
    const float top = rect.y0 + static_cast<float>(row);
    fill(canvas, {rect.x0, top, rect.x1, top + 1}, color);
  }
}

}  // namespace

void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face) {
  if (!has_area(rect)) {
    return;
  }
  if (face.colors.front() == face.colors.back() || !has_way(rect, face.flow)) {
    fill(canvas, rect, face.colors.front());
  } else {
    canvas.fill_rect(rect, gradient(rect, face));
  }
  // as wide as in the original, less in a narrow surface
  constexpr float glow_width = 10;
  constexpr float dusk_width = 4;
  const float third = rect.width() / 3;
  if (face.glow != 0) {
    const gfx::Color tone = face.glow > 0 ? white : face.line;
    draw_fading(
        canvas,
        {rect.x0, rect.y0, rect.x0 + std::min(glow_width, third), rect.y1},
        tone.with_alpha(std::fabs(face.glow)), tone.with_alpha(0));
  }
  if (face.dusk > 0) {
    draw_fading(
        canvas,
        {rect.x1 - std::min(dusk_width, third), rect.y0, rect.x1, rect.y1},
        black.with_alpha(0), black.with_alpha(face.dusk));
  }
  if (face.stripes) {
    // the stripes of the window shine through
    constexpr gfx::Color shine = hex(0x7474B0, 0.05F);
    draw_rows(canvas, rect, 3, shine);
  }
}

void draw_paper(gfx::Canvas& canvas, const gfx::Rect& rect,
                const Theme& theme) {
  if (has_area(rect)) {
    fill(canvas, rect, theme.paper);
    draw_rows(canvas, rect, 1, theme.stripe);
  }
}

void draw_disk(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face) {
  if (!has_area(rect)) {
    return;
  }
  canvas.fill_ellipse(rect, {.color = face.line});
  if (const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
      has_area(inside)) {
    canvas.fill_ellipse(inside, gradient(inside, face));
  }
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
    draw(theme.edge, theme.soft);
  } else {
    draw(theme.light, theme.edge);
    draw(theme.soft, theme.shade);
  }
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
              BorderFlags borders, float width) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, face.line, borders, width);
  draw_face(canvas, inside, face);
}

namespace {

constexpr auto left_rows = std::to_array<std::string_view>(
    {"...#", "..##", ".###", "####", ".###", "..##", "...#"});
constexpr auto right_rows = std::to_array<std::string_view>(
    {"#...", "##..", "###.", "####", "###.", "##..", "#..."});
constexpr auto up_rows = std::to_array<std::string_view>(
    {"...#...", "..###..", ".#####.", "#######"});
constexpr auto down_rows = std::to_array<std::string_view>(
    {"#######", ".#####.", "..###..", "...#..."});
constexpr auto cross_rows = std::to_array<std::string_view>(
    {"##..##", "######", ".####.", ".####.", "######", "##..##"});
constexpr auto tick_rows =
    std::to_array<std::string_view>({".......", "......#", ".....##", "#...##.",
                                     "##.##..", ".###...", "..#...."});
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
      {"...#...", "..###..", ".#####.", "#######", ".......", ".......",
       ".......", ".......", "#######", ".#####.", "..###..", "...#..."});
  if (has_area(rect)) {
    draw_pattern(canvas, middle_of(rect, rows, scale), rows, '#', color);
  }
}

void draw_cross(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_pattern(canvas, middle_of(rect, cross_rows, scale), cross_rows, '#',
                 color);
  }
}

void draw_tick(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_pattern(canvas, middle_of(rect, tick_rows, scale), tick_rows, '#',
                 color);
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

}  // namespace smokeylook::details
