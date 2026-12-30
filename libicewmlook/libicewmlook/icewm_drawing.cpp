// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libicewmlook/private/icewm_drawing.hpp>

#include <libicewmlook/private/icewm_colors.hpp>
#include <libicewmlook/private/icewm_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <span>

namespace icewmlook::details {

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

}  // namespace icewmlook::details
