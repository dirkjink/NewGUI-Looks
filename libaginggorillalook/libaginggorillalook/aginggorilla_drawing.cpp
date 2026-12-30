// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaginggorillalook/private/aginggorilla_drawing.hpp>

#include <libaginggorillalook/private/aginggorilla_colors.hpp>
#include <libaginggorillalook/private/aginggorilla_control_look.hpp>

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
#include <span>
#include <string_view>

namespace aginggorillalook::details {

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
  return make_theme(palette.get(ColorRole::panel_background));
}

Accent accent_of(const Palette& palette) {
  return {.color = palette.get(ColorRole::status_bar),
          .text = text_on(palette.get(ColorRole::status_bar))};
}

gfx::Color mark_color_of(const Palette& palette) {
  return mark_on(theme_of(palette), accent_of(palette).color);
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

namespace {

gfx::Paint gradient(const gfx::Rect& rect, const Face& face) {
  constexpr float half = 0.5F;
  gfx::Point start{rect.x0, rect.y0};
  gfx::Point end{rect.x0, rect.y1};
  if (face.flow == Flow::right) {
    end = {rect.x1, rect.y0};
  } else if (face.flow == Flow::corner) {
    // the direction and the reach of the line nearest to the pixels measured
    constexpr float across = 0.643F;
    constexpr float down = 0.766F;
    constexpr float reach = 0.4375F;
    const gfx::Point middle{(rect.x0 + rect.x1) * half,
                            (rect.y0 + rect.y1) * half};
    const float length = (rect.width() + rect.height()) * half * reach;
    start = {middle.x - (across * length), middle.y - (down * length)};
    end = {middle.x + (across * length), middle.y + (down * length)};
  }
  return {.gradient =
              gfx::LinearGradient{.p0 = start,
                                  .p1 = end,
                                  .stops = {{{.offset = 0, .color = face.from},
                                             {.offset = 1, .color = face.to}}},
                                  .count = 2}};
}

// The rows of \a rect in turns in the two colors of \a face.
void draw_stripes(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const Face& face) {
  fill(canvas, rect, face.from);
  // more rows than that are on no screen
  constexpr float most = 8192;
  const auto rows = static_cast<int>(std::min(rect.height(), most));
  for (int row = 1; row < rows; row += 2) {
    const float top = rect.y0 + static_cast<float>(row);
    fill(canvas, {rect.x0, top, rect.x1, top + 1}, face.to);
  }
}

}  // namespace

void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face) {
  if (!has_area(rect)) {
    return;
  }
  if (face.from == face.to) {
    fill(canvas, rect, face.from);
  } else if (face.flow == Flow::stripes) {
    draw_stripes(canvas, rect, face);
  } else {
    canvas.fill_rect(rect, gradient(rect, face));
  }
  if (face.has_edge) {
    // the light lines reach the corners
    gfx::Rect edge = rect;
    draw_lines(canvas, edge, face.shade,
               BorderFlags(Border::right) | Border::bottom);
    edge = rect;
    draw_lines(canvas, edge, face.light,
               BorderFlags(Border::left) | Border::top);
  }
}

void draw_disk(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
               const gfx::Color& line) {
  if (!has_area(rect)) {
    return;
  }
  canvas.fill_ellipse(rect, {.color = line});
  if (const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
      has_area(inside)) {
    canvas.fill_ellipse(inside, gradient(inside, face));
  }
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
              const gfx::Color& line, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, line, borders);
  draw_face(canvas, inside, face);
}

void draw_ball(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face) {
  draw_disk(canvas, box_in(rect, ball_size), face, black);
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
constexpr auto cross_rows =
    std::to_array<std::string_view>({"##...##", "###.###", ".#####.", "..###..",
                                     ".#####.", "###.###", "##...##"});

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
  // how much of the color there is: the originals have soft edges
  constexpr float most = 0.7F;
  constexpr float some = 0.25F;
  const gfx::Rect place = middle_of(rect, rows, scale);
  draw_pattern(canvas, place, rows, '#', color);
  draw_pattern(canvas, place, rows, 'o', color.with_alpha(color.a * most));
  draw_pattern(canvas, place, rows, '-', color.with_alpha(color.a * some));
}

void draw_ball_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const gfx::Color& color, float scale) {
  // as measured on the button that opens the menu of a window
  constexpr auto rows = std::to_array<std::string_view>(
      {"-ooooo-", "-#####-", ".o###o.", ".-###-.", "..o#o..", "..-#-..",
       "...o..."});
  draw_sign(canvas, rect, rows, color, scale);
}

void draw_cross(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& color, float scale) {
  if (has_area(rect)) {
    draw_pattern(canvas, middle_of(rect, cross_rows, scale), cross_rows, '#',
                 color);
  }
}

}  // namespace aginggorillalook::details
