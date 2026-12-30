// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libicewmlook/private/icewm_drawing.hpp>

#include <libicewmlook/private/icewm_colors.hpp>
#include <libicewmlook/private/icewm_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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

namespace icewmlook::details {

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

gfx::Color title_top_of(const Theme& theme, const gfx::Color& title) {
  return theme.dark ? surface_of(title).light : hex(0xFFFFFF);
}

gfx::Color title_text_of(const Theme& theme, const gfx::Color& title) {
  constexpr float middle = 0.5F;
  const bool light =
      !theme.dark || is_light(mix(title_top_of(theme, title), title, middle));
  return light ? hex(0x000000) : hex(0xFFFFFF);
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

constexpr BorderFlags upper_sides = BorderFlags(Border::left) | Border::top;

}  // namespace

void draw_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& upper, const gfx::Color& lower,
               BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect inside = inset_sides(rect, line_width, borders);
  if (borders.has(Border::top)) {
    fill(canvas, {rect.x0, rect.y0, inside.x1, rect.y0 + line_width}, upper);
  }
  if (borders.has(Border::left)) {
    fill(canvas, {rect.x0, rect.y0, rect.x0 + line_width, inside.y1}, upper);
  }
  if (borders.has(Border::bottom)) {
    fill(canvas, {inside.x0, rect.y1 - line_width, rect.x1, rect.y1}, lower);
  }
  if (borders.has(Border::right)) {
    fill(canvas, {rect.x1 - line_width, inside.y0, rect.x1, rect.y1}, lower);
  }
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const Surface& surface, Relief relief, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  fill(canvas, inset_sides(rect, line_width, borders), surface.face);
  const bool raised = relief == Relief::raised;
  draw_edge(canvas, rect, raised ? surface.light : surface.dark,
            raised ? surface.dark : surface.light, borders);
}

void draw_button_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const Surface& surface, bool pressed,
                      BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  const BorderFlags upper = borders & upper_sides;
  const BorderFlags lower = borders & ~upper_sides;
  gfx::Rect inside = inset_sides(rect, line_width, borders);
  if (!pressed) {
    // the corners belong to the lines below and at the right
    gfx::Rect line = rect;
    draw_lines(canvas, line, line_color, lower);
    line = inset_sides(rect, line_width, lower);
    draw_lines(canvas, line, surface.light, upper);
    draw_lines(canvas, inside, surface.dark, lower);
    return;
  }
  // here the corners belong to the lines above and at the left
  gfx::Rect line = rect;
  draw_lines(canvas, line, surface.light, lower);
  line = rect;
  draw_lines(canvas, line, line_color, upper);
  draw_lines(canvas, inside, surface.dark, upper);
}

void draw_button_box(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const Surface& surface, bool pressed,
                     BorderFlags borders) {
  fill(canvas, rect, surface.face);
  draw_button_edge(canvas, rect, surface, pressed, borders);
}

void draw_rule(gfx::Canvas& canvas, gfx::Rect& rect, const Surface& surface,
               BorderFlags borders) {
  draw_lines(canvas, rect, surface.dark, borders);
  draw_lines(canvas, rect, surface.light, borders);
}

void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color, bool corner) {
  // a view's size is not bounded, a screen's is
  constexpr float longest = 8192;
  constexpr float least = 2;
  if (!has_area(rect) || rect.width() < least || rect.height() < least) {
    return;
  }
  const auto width = static_cast<std::int32_t>(std::min(rect.width(), longest));
  const auto height =
      static_cast<std::int32_t>(std::min(rect.height(), longest));
  const auto dot = [&](std::int32_t across, std::int32_t down) {
    const float x = rect.x0 + static_cast<float>(across);
    const float y = rect.y0 + static_cast<float>(down);
    fill(canvas, gfx::Rect{x, y, x + line_width, y + line_width}, color);
  };
  // the line goes on around the corners, so that each side begins with a dot or
  // with a gap
  const std::int32_t right = width - 1;
  const std::int32_t bottom = height - 1;
  for (std::int32_t x = corner ? 0 : 2; x < width; x += 2) {
    dot(x, 0);
  }
  for (std::int32_t x = bottom % 2; x < width; x += 2) {
    dot(x, bottom);
  }
  for (std::int32_t y = 2; y < bottom; y += 2) {
    dot(0, y);
  }
  for (std::int32_t y = right % 2 == 0 ? 2 : 1; y < bottom; y += 2) {
    dot(right, y);
  }
}

void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect,
               const Surface& surface, layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  constexpr int lines = 6;
  constexpr float length = 2.0F * lines;
  constexpr float most = 7;  // across the handle
  constexpr float around = 4;
  constexpr float beside = 1;
  const bool upright = orientation == layout::Orientation::vertical;
  const float run = upright ? rect.height() : rect.width();
  const float depth = upright ? rect.width() : rect.height();
  const float across = std::min(most, depth - (2 * beside));
  if (run < length + (2 * around) || across < 1) {
    return;
  }
  // as measured: one across lies a pixel further to the left
  const float start = std::floor((run - line_width) / 2) - (length / 2) -
                      (upright ? 0 : line_width);
  const float side = std::floor((depth - across) / 2);
  for (int i = 0; i < 2 * lines; i++) {
    const float along = start + static_cast<float>(i);
    fill(canvas,
         upright
             ? gfx::Rect{rect.x0 + side, rect.y0 + along,
                         rect.x0 + side + across, rect.y0 + along + line_width}
             : gfx::Rect{rect.x0 + along, rect.y0 + side,
                         rect.x0 + along + line_width, rect.y0 + side + across},
         i % 2 == 0 ? surface.dark : surface.light);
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

}  // namespace icewmlook::details
