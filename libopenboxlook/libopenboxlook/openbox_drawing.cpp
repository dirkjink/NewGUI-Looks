// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenboxlook/private/openbox_drawing.hpp>

#include <libopenboxlook/private/openbox_colors.hpp>
#include <libopenboxlook/private/openbox_control_look.hpp>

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
#include <cstdint>
#include <span>
#include <string_view>

namespace openboxlook::details {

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

Accent accent_of(const Palette& palette) {
  const gfx::Color top = palette.get(ColorRole::status_bar);
  const gfx::Color bottom = palette.get(ColorRole::window_tab);
  // the blue of the theme has its measured companions, another accent such as
  // are as far from it
  constexpr float lighter_end = 0.95F;
  constexpr float darker = 0.78F;
  const bool own = top == hex(0x6375CE);
  return {.face = {.top = top, .bottom = bottom},
          .chosen = {.top = bottom,
                     .bottom = own ? hex(0x5A71C5) : shade(top, lighter_end)},
          .pressed = own ? hex(0x4C59A6) : shade(top, darker),
          .text = palette.get(ColorRole::window_text)};
}

Ends ends_of(const Palette& palette, const gfx::Color& color) {
  const Ends active = accent_of(palette).face;
  return {.top = color,
          .bottom = color == active.top ? active.bottom : lower_end(color)};
}

Ends face_of(const Theme& theme) {
  return {.top = theme.top, .bottom = theme.bottom};
}

Ends handle_of(const Theme& theme) {
  return {.top = theme.panel, .bottom = theme.slot};
}

gfx::Color focus_color_of(const Palette& palette) {
  // what differs enough from the window
  constexpr float lighter = 0.35F;
  const Ends active = accent_of(palette).face;
  return theme_of(palette).dark ? mix(active.top, hex(0xFFFFFF), lighter)
                                : active.bottom;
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

gfx::Paint gradient(const gfx::Rect& rect, const Ends& ends) {
  // the first row has the first color itself: half a pixel further down than
  // the canvas would have it
  constexpr float half = 0.5F;
  return {.gradient = gfx::LinearGradient{
              .p0 = {rect.x0, rect.y0 + half},
              .p1 = {rect.x0, rect.y1 + half},
              .stops = {{{.offset = 0, .color = ends.top},
                         {.offset = 1, .color = ends.bottom}}},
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

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
              const Ends& face, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, theme.line, borders);
  fill(canvas, inside, gradient(inside, face));
}

namespace {

// The upper right pixel of a surface with an edge, as measured: that of a menu
// belongs to its right side, that of a pressed button to its upper one.
enum class Corner : std::uint8_t { of_right, of_top };

// One color with an edge above and at the left and one on the other sides.
void draw_beveled(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color, const gfx::Color& before,
                  const gfx::Color& after, Corner corner) {
  if (!has_area(rect)) {
    return;
  }
  fill(canvas, rect, before);
  fill(canvas, {rect.x0 + line_width, rect.y0 + line_width, rect.x1, rect.y1},
       after);
  if (corner == Corner::of_right) {
    fill(canvas,
         {std::max(rect.x0, rect.x1 - line_width), rect.y0, rect.x1,
          std::min(rect.y1, rect.y0 + line_width)},
         after);
  }
  fill(canvas, rect.inset_by_copy(line_width, line_width), color);
}

}  // namespace

void draw_raised(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                 BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, theme.line, borders);
  draw_beveled(canvas, inside, theme.panel, theme.high, theme.low,
               Corner::of_right);
}

void draw_pressed(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color) {
  // as measured
  constexpr float darker = 0.75F;
  constexpr float lighter = 1.5F;
  draw_beveled(canvas, rect, color, shade(color, darker), shade(color, lighter),
               Corner::of_top);
}

namespace {

constexpr auto right_rows = std::to_array<std::string_view>(
    {"#...", "##..", "###.", "####", "###.", "##..", "#..."});
constexpr auto left_rows = std::to_array<std::string_view>(
    {"...#", "..##", ".###", "####", ".###", "..##", "...#"});
constexpr auto down_rows = std::to_array<std::string_view>(
    {"#######", ".#####.", "..###..", "...#..."});
constexpr auto up_rows = std::to_array<std::string_view>(
    {"...#...", "..###..", ".#####.", "#######"});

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

// A pattern in the middle of \a rect, scaled to whole pixels.
void draw_middle(gfx::Canvas& canvas, const gfx::Rect& rect,
                 std::span<const std::string_view> rows,
                 const gfx::Color& color, float scale) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Size size = size_of(rows);
  draw_pattern(
      canvas,
      box_in(rect, {std::round(size.w * scale), std::round(size.h * scale)}),
      rows, '#', color);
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
    draw_middle(canvas, rect, arrow_rows(direction), color, scale);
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

gfx::Size size_of(std::span<const std::string_view> rows) {
  return rows.empty() ? gfx::Size{}
                      : gfx::Size{static_cast<float>(rows.front().size()),
                                  static_cast<float>(rows.size())};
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

}  // namespace openboxlook::details
