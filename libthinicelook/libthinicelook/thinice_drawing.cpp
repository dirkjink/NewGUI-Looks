// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libthinicelook/private/thinice_drawing.hpp>

#include <libthinicelook/private/thinice_colors.hpp>
#include <libthinicelook/private/thinice_control_look.hpp>

#include <liblookcommon/drawing.hpp>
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
#include <span>
#include <string_view>

namespace thinicelook::details {

using lookcommon::is_diagonal;
using lookcommon::triangle_in;
using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The font size the lengths of the look are for.
constexpr float base_font_size = 12;

}  // namespace

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    base_font_size);
}

Theme theme_of(const Palette& palette) {
  return make_theme(palette.get(ColorRole::panel_background),
                    palette.get(ColorRole::list_selected_background));
}

gfx::Color text_color_of(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? theme.gray : theme.ink;
}

namespace {

constexpr BorderFlags upper_sides = BorderFlags(Border::left) | Border::top;

}  // namespace

void draw_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& upper, const gfx::Color& lower,
               BorderFlags borders) {
  if (has_area(rect)) {
    gfx::Rect line = rect;
    draw_lines(canvas, line, lower, borders & ~upper_sides);
    line = rect;
    if (borders.has(Border::right)) {
      line.x1 -= line_width;
    }
    if (borders.has(Border::bottom)) {
      line.y1 -= line_width;
    }
    draw_lines(canvas, line, upper, borders & upper_sides);
  }
}

void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const Surface& surface, Relief relief, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  fill(canvas, rect, surface.face);
  switch (relief) {
    case Relief::raised:
      draw_edge(canvas, rect, surface.light, surface.dark, borders);
      break;
    case Relief::sunk:
      draw_edge(canvas, rect, surface.dark, surface.light, borders);
      break;
    case Relief::flat:
      draw_edge(canvas, rect, surface.dark, surface.dark, borders);
      break;
  }
}

void draw_dots(gfx::Canvas& canvas, const gfx::Rect& rect,
               const Surface& surface, layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  constexpr float size = 3;
  constexpr float period = 8;
  constexpr float most = 5;
  constexpr auto dot = std::to_array<std::string_view>({"dd.", "d.l", ".ll"});
  const bool upright = orientation == layout::Orientation::vertical;
  const float run = upright ? rect.height() : rect.width();
  const float depth = upright ? rect.width() : rect.height();
  const float count = std::min(std::floor((run - size) / period) + 1, most);
  if (count < 1 || depth < size) {
    return;
  }
  const float length = ((count - 1) * period) + size;
  // of an odd rest the larger part lies before the row
  const float before = std::ceil((run - length) / 2);
  const float beside = std::floor((depth - size) / 2);
  const gfx::Point start{rect.x0 + (upright ? beside : before),
                         rect.y0 + (upright ? before : beside)};
  for (int i = 0; i < static_cast<int>(count); i++) {
    const float along = static_cast<float>(i) * period;
    const gfx::Rect place =
        gfx::Rect{start.x, start.y, start.x + size, start.y + size}
            .offset_by_copy(upright ? 0 : along, upright ? along : 0);
    draw_pattern(canvas, place, dot, 'd', surface.dark);
    draw_pattern(canvas, place, dot, 'l', surface.light);
  }
}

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

gfx::Color checked_color_of(const Theme& theme, bool disabled) {
  if (!theme.dark) {
    return theme.pressed;
  }
  return disabled ? theme.gray : theme.chosen;
}

void draw_checked(gfx::Canvas& canvas, const gfx::Rect& box,
                  const Surface& around, const gfx::Color& pressed) {
  draw_box(canvas, box,
           {.face = pressed, .light = around.light, .dark = around.dark},
           Relief::sunk);
}

namespace {

// How many rows of \a height a handle's slanted corner takes.
int slant_of(int width, int height) {
  return std::min((std::min(width, height) + 1) / 2,
                  std::max(width, height) / 2);
}

// The slashes of a handle, \a depth thick and \a length long: every pixel is
// drawn by \a dot(along, across, whether it is light).
template <typename Dot>
void draw_slashes(int length, int depth, const Dot& dot) {
  constexpr int inset = 2;
  constexpr int apart = 4;
  constexpr int least = 3;
  const int size = depth - (2 * inset);
  const int whole = size + apart + 1;
  if (size < least || length < whole + (2 * inset)) {
    return;
  }
  const int start = (length - whole + 1) / 2;
  for (int i = 0; i < size; i++) {
    const int along = start + size - 1 - i;
    for (const int slash : {0, apart}) {
      dot(along + slash, inset + i, false);
      dot(along + slash + 1, inset + i, true);
    }
  }
}

}  // namespace

void draw_handle(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const Surface& surface, layout::Orientation orientation,
                 bool slashes) {
  // a view's size is not bounded, a screen's is
  constexpr float longest = 8192;
  if (!has_area(rect)) {
    return;
  }
  const int width = static_cast<int>(std::min(rect.width(), longest));
  const int height = static_cast<int>(std::min(rect.height(), longest));
  if (width < 1 || height < 1) {
    return;
  }
  // pixels of the handle, counted from its upper left one
  const auto cells = [&](int left, int top, int right, int bottom,
                         const gfx::Color& color) {
    fill(canvas,
         {rect.x0 + static_cast<float>(left), rect.y0 + static_cast<float>(top),
          rect.x0 + static_cast<float>(right),
          rect.y0 + static_cast<float>(bottom)},
         color);
  };
  const int slant = slant_of(width, height);
  const auto draw_rows = [&](int from, int to) {
    const int left = std::max(0, slant - from);
    const int right = width - 1 - std::max(0, slant - (height - 1 - from));
    cells(left, from, right, to, surface.face);
    cells(left, from, left + 1, to, surface.light);
    cells(right, from, right + 1, to, surface.dark);
  };
  const int upper = std::min(slant, height);
  const int lower = std::max(upper, height - slant);
  for (int row = 0; row < upper; row++) {
    draw_rows(row, row + 1);
  }
  if (lower > upper) {
    draw_rows(upper, lower);
  }
  for (int row = lower; row < height; row++) {
    draw_rows(row, row + 1);
  }
  cells(slant, 0, width - 1, 1, surface.light);
  cells(0, height - 1, width - slant, height, surface.dark);
  if (!slashes) {
    return;
  }
  const bool level = orientation == layout::Orientation::horizontal;
  draw_slashes(level ? width : height, level ? height : width,
               [&](int along, int across, bool light) {
                 const int x = level ? along : across;
                 const int y = level ? across : along;
                 cells(x, y, x + 1, y + 1,
                       light ? surface.light : surface.dark);
               });
}

}  // namespace thinicelook::details
