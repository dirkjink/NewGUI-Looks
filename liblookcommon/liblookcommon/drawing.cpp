// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace lookcommon {

namespace gfx = ngui::gfx;
namespace layout = ngui::layout;
namespace text = ngui::text;
using ngui::look::ArrowDirection;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ControlState;
using ngui::look::ControlStateFlags;

bool has_area(const gfx::Rect& rect) {
  return rect.is_finite() && !rect.is_empty();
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

gfx::Rect square_in(const gfx::Rect& rect, float side) {
  const float half =
      std::max(0.0F, std::min({side, rect.width(), rect.height()})) / 2;
  const float x = (rect.x0 + rect.x1) / 2;
  const float y = (rect.y0 + rect.y1) / 2;
  return {x - half, y - half, x + half, y + half};
}

gfx::Rect inset_sides(const gfx::Rect& rect, float by, BorderFlags borders) {
  return {rect.x0 + (borders.has(Border::left) ? by : 0),
          rect.y0 + (borders.has(Border::top) ? by : 0),
          rect.x1 - (borders.has(Border::right) ? by : 0),
          rect.y1 - (borders.has(Border::bottom) ? by : 0)};
}

gfx::Rect strip_of(const gfx::Rect& rect, Border side, float thickness) {
  switch (side) {
    case Border::top:
      return {rect.x0, rect.y0, rect.x1,
              std::min(rect.y0 + thickness, rect.y1)};
    case Border::bottom:
      return {rect.x0, std::max(rect.y1 - thickness, rect.y0), rect.x1,
              rect.y1};
    case Border::left:
      return {rect.x0, rect.y0, std::min(rect.x0 + thickness, rect.x1),
              rect.y1};
    case Border::right:
      return {std::max(rect.x1 - thickness, rect.x0), rect.y0, rect.x1,
              rect.y1};
  }
  return rect;
}

gfx::Rect strip_of(const gfx::Rect& rect, Border side, float from, float to) {
  switch (side) {
    case Border::top:
      return {rect.x0, std::min(rect.y0 + from, rect.y1), rect.x1,
              std::min(rect.y0 + to, rect.y1)};
    case Border::bottom:
      return {rect.x0, std::max(rect.y1 - to, rect.y0), rect.x1,
              std::max(rect.y1 - from, rect.y0)};
    case Border::left:
      return {std::min(rect.x0 + from, rect.x1), rect.y0,
              std::min(rect.x0 + to, rect.x1), rect.y1};
    case Border::right:
      return {std::max(rect.x1 - to, rect.x0), rect.y0,
              std::max(rect.x1 - from, rect.x0), rect.y1};
  }
  return rect;
}

gfx::Radii inner_radii(const gfx::Radii& radii, float by) {
  const auto inner = [by](float radius) { return std::max(0.0F, radius - by); };
  return {.tl = inner(radii.tl),
          .tr = inner(radii.tr),
          .br = inner(radii.br),
          .bl = inner(radii.bl)};
}

gfx::Radii radii_of(float radius, BorderFlags borders) {
  const auto corner = [&](Border one, Border other) {
    return borders.has(one) && borders.has(other) ? radius : 0.0F;
  };
  return {.tl = corner(Border::top, Border::left),
          .tr = corner(Border::top, Border::right),
          .br = corner(Border::bottom, Border::right),
          .bl = corner(Border::bottom, Border::left)};
}

Border page_side(Border side) {
  switch (side) {
    case Border::top:
      return Border::bottom;
    case Border::bottom:
      return Border::top;
    case Border::left:
      return Border::right;
    case Border::right:
      return Border::left;
  }
  return Border::bottom;
}

bool is_on(ControlStateFlags flags) {
  return flags.has_any(ControlState::activated |
                       ControlState::partially_activated);
}

bool is_pressed(ControlStateFlags flags) {
  return flags.has(ControlState::clicked) && !flags.has(ControlState::disabled);
}

bool shows_focus(ControlStateFlags flags) {
  return flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
}

float line_height(const text::TextSystem& text) {
  const text::FontHeight height = text.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading);
}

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

bool is_diagonal(ArrowDirection direction) {
  return direction != ArrowDirection::up && direction != ArrowDirection::down &&
         direction != ArrowDirection::left &&
         direction != ArrowDirection::right;
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, paint);
  }
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  fill(canvas, rect, gfx::Paint{.color = color});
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

gfx::Rect pattern_in(const gfx::Rect& rect,
                     std::span<const std::string_view> rows, float scale) {
  return box_in(rect,
                {std::round(static_cast<float>(rows.front().size()) * scale),
                 std::round(static_cast<float>(rows.size()) * scale)});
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
    fill(canvas, gfx::Rect{x, y, x + 1, y + 1}, color);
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

void draw_dotted_sides(gfx::Canvas& canvas, const gfx::Rect& rect,
                       const gfx::Color& color) {
  // a view's size is not bounded, a screen's is
  constexpr float longest = 8192;
  constexpr float period = 2;
  if (!has_area(rect) || rect.width() < period || rect.height() < period) {
    return;
  }
  const auto dots = [&](float length) {
    return static_cast<std::int32_t>(
        std::ceil(std::floor(std::min(length, longest)) / period));
  };
  const std::int32_t across = dots(rect.width());
  const std::int32_t down = dots(rect.height() - 1);
  const auto dot = [&](float x, float y) {
    fill(canvas, gfx::Rect{x, y, x + 1, y + 1}, color);
  };
  for (std::int32_t i = 0; i < across; i++) {
    const float x = rect.x0 + (static_cast<float>(i) * period);
    dot(x, rect.y0);
    dot(x, rect.y1 - 1);
  }
  // the first ones are those of the line above
  for (std::int32_t i = 1; i < down; i++) {
    const float y = rect.y0 + (static_cast<float>(i) * period);
    dot(rect.x0, y);
    dot(rect.x1 - 1, y);
  }
}

}  // namespace lookcommon
