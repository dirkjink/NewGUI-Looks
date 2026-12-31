// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenlooklook/private/open_look_window_decorator.hpp>

#include <libopenlooklook/private/open_look_colors.hpp>
#include <libopenlooklook/private/open_look_control_look.hpp>
#include <libopenlooklook/private/open_look_drawing.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace openlooklook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/open-look-look.md, "Window frame".
constexpr float frame_width = 5;
// The black line around it, with the focus and without
constexpr float active_line = 3;
constexpr float inactive_line = 2;
// The corners: two arms as wide as the frame
constexpr float corner_length = 11;
// The title bar, that of a floating window; the last two lines are carved
constexpr float caption_height = 22;
constexpr float small_caption_height = 18;
// The buttons stand in cells at both ends of the title bar
constexpr float button_size = 16;
constexpr float cell_width = 22;
constexpr float arrow_half = 3;
// The carved lines above and below the title of the active window
constexpr float title_line_gap = 3;
constexpr float title_margin = 6;

// from the left end of the title bar on, the last one at its right end
constexpr std::array buttons{Region::minimize_button, Region::close_button,
                             Region::zoom_button};

// Whether a window of this look has a small title bar.
bool is_small(WindowLook look) { return look == WindowLook::floating; }

float caption_height_of(WindowLook look) {
  return is_small(look) ? small_caption_height : caption_height;
}

// A raised corner of the frame \a frame: two arms that meet.
void draw_corner(gfx::Canvas& canvas, const gfx::Rect& frame,
                 const Shades& shades, bool left, bool top) {
  const float long_x = std::min(corner_length, frame.width() / 2);
  const float long_y = std::min(corner_length, frame.height() / 2);
  const auto at = [&](float width, float height) {
    const float x = left ? frame.x0 : frame.x1 - width;
    const float y = top ? frame.y0 : frame.y1 - height;
    return gfx::Rect{x, y, x + width, y + height};
  };
  const gfx::Rect across = at(long_x, std::min(frame_width, long_y));
  const gfx::Rect upright = at(std::min(frame_width, long_x), long_y);
  for (gfx::Rect arm : {across, upright}) {
    if (has_area(arm)) {
      draw_surface(canvas, arm, shades, Edge::raised, shades.surface);
    }
  }
  // where the arms meet, only the lines go on that are the frame's outer ones
  gfx::Rect joint = at(upright.width(), across.height());
  fill(canvas, joint, shades.surface);
  // the pixel between the inner lines of the arms
  const float inner_x = left ? joint.x1 - line_width : joint.x0;
  const float inner_y = top ? joint.y1 - line_width : joint.y0;
  fill(canvas, {inner_x, inner_y, inner_x + line_width, inner_y + line_width},
       top ? shades.dark : shades.light);
  draw_edge(canvas, joint, shades, Edge::raised,
            BorderFlags(left ? Border::left : Border::right) |
                (top ? Border::top : Border::bottom));
}

// The pushpin in the middle of \a area: stuck in one sees its head from above,
// pulled out it lies on its side.
void draw_pin(gfx::Canvas& canvas, const gfx::Rect& area, const Shades& shades,
              bool pulled) {
  constexpr gfx::Size size{15, 13};
  const gfx::Rect box = box_in(area, size);
  if (box.width() < size.w || box.height() < size.h) {
    return;
  }
  const auto part = [&](float x0, float y0, float x1, float y1) {
    return gfx::Rect{box.x0 + x0, box.y0 + y0, box.x0 + x1, box.y0 + y1};
  };
  if (pulled) {
    // the needle, the collar and the head
    fill(canvas, part(0, 6, 6, 7), shades.light);
    fill(canvas, part(0, 7, 6, 8), shades.dark);
    for (gfx::Rect piece :
         {part(9, 4, 12, 10), part(6, 1, 9, 13), part(12, 2, 15, 12)}) {
      draw_surface(canvas, piece, shades, Edge::raised, shades.groove);
    }
    return;
  }
  // the shadow, the collar and the head on it
  canvas.fill_ellipse(part(2, 6, 12, 13), {.color = shades.dark});
  draw_capsule(canvas, part(1, 3, 10, 12), shades, Edge::raised, shades.groove);
  draw_capsule(canvas, part(4, 0, 13, 9), shades, Edge::raised, shades.groove);
}

}  // namespace

OpenLookWindowDecorator::OpenLookWindowDecorator(const text::TextSystem& text)
    : lookcommon::WindowFrame(text,
                              {.order = buttons, .small_only_closes = true}) {}

float OpenLookWindowDecorator::bar_width() const {
  const int shown = button_count();
  return std::max(content_size().w, static_cast<float>(shown) * cell_width);
}

gfx::Insets OpenLookWindowDecorator::edges() const {
  const float top = has_title_bar()
                        ? frame_width + caption_height_of(window_look())
                        : frame_width;
  return {.left = frame_width,
          .top = top,
          .right = frame_width,
          .bottom = frame_width};
}

std::vector<gfx::Rect> OpenLookWindowDecorator::footprint() const {
  return sides(content_size().w);
}

gfx::Rect OpenLookWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // the frame above it resizes the window
  return {0, -caption_height_of(window_look()), bar_width(), 0};
}

gfx::Rect OpenLookWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = title_bar_rect();
  if (button == Region::zoom_button) {
    return {bar.x1 - cell_width, bar.y0, bar.x1, bar.y1 - edge_width};
  }
  const float left =
      button == Region::close_button && is_enabled(Region::minimize_button)
          ? bar.x0 + cell_width
          : bar.x0;
  return {left, bar.y0, left + cell_width, bar.y1 - edge_width};
}

gfx::Rect OpenLookWindowDecorator::caption_rect() const {
  gfx::Rect area = title_bar_rect();
  area.y1 -= edge_width;
  for (const Region button : buttons) {
    if (!is_enabled(button)) {
      continue;
    }
    const gfx::Rect cell = button_rect(button);
    if (button == Region::zoom_button) {
      area.x1 = cell.x0;
    } else {
      area.x0 = std::max(area.x0, cell.x1);
    }
  }
  return area;
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
OpenLookWindowDecorator::resize_areas() const {
  // the frame itself: strips along the edges, and corners of two arms each
  // the corners are longer than one sees them, so that they are easy to hit
  constexpr float reach = 2 * corner_length;
  gfx::Insets grip = edges();
  grip.top = frame_width;
  return resize_strips(grip, corner_within(reach, frame_width));
}

void OpenLookWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  const Palette& palette = context.palette;
  const Shades shades = panel_shades(palette);
  fill(canvas, frame,
       palette.get(is_focus() ? ColorRole::window_border
                              : ColorRole::window_inactive_border));
  const float line = is_focus() ? active_line : inactive_line;
  fill(canvas, frame.inset_by_copy(line, line), shades.surface);
  if (is_resizable()) {
    for (const bool left : {true, false}) {
      for (const bool top : {true, false}) {
        draw_corner(canvas, frame, shades, left, top);
      }
    }
  }
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  draw_caption(context);
  for (const Region button : buttons) {
    draw_button(context, button);
  }
}

void OpenLookWindowDecorator::draw_button(DrawContext& context,
                                          Region button) const {
  const gfx::Rect cell = button_rect(button);
  if (!has_area(cell)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = panel_shades(context.palette);
  const bool pressed = is_pressed(button);
  if (button == Region::close_button) {
    draw_pin(canvas, cell, shades, pressed);
    return;
  }
  const gfx::Rect box = box_in(cell, {button_size, button_size});
  draw_box(canvas, box, shades, pressed);
  if (button == Region::minimize_button) {
    draw_carved_arrow(canvas, box, ArrowDirection::down, shades, arrow_half);
    return;
  }
  // a window, carved like the triangle
  constexpr float sign_size = 8;
  gfx::Rect sign = box_in(box, {sign_size, sign_size});
  draw_surface(canvas, sign, shades, Edge::sunken, shades.groove);
}

void OpenLookWindowDecorator::draw_caption(DrawContext& context) const {
  const gfx::Rect bar = title_bar_rect();
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const Shades shades = panel_shades(palette);
  // a carved line separates it from the content
  gfx::Rect foot{bar.x0, bar.y1 - edge_width, bar.x1, bar.y1};
  draw_edge(canvas, foot, shades, Edge::sunken);
  const gfx::Rect area = caption_rect();
  if (!has_area(area)) {
    return;
  }
  if (is_focus()) {
    // light above dark: raised, as the lines are drawn from end to end
    gfx::Rect upper{area.x0, area.y0, area.x1, area.y0 + edge_width};
    gfx::Rect lower{area.x0, area.y1 - title_line_gap, area.x1,
                    area.y1 - title_line_gap + edge_width};
    draw_edge(canvas, upper, shades, Edge::raised);
    draw_edge(canvas, lower, shades, Edge::raised);
  }
  const float room = area.width() - (2 * title_margin);
  if (title().empty() || !(room > 0)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
  const std::string shown = fitted_title(system, role, room);
  const text::FontHeight height = system.height(role);
  const float width = system.string_width(shown, role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(
          canvas,
          {area.x0 +
               std::max(title_margin, std::floor((area.width() - width) / 2)),
           std::round(baseline)},
          {.color = palette.get(is_focus() ? ColorRole::window_text
                                           : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace openlooklook::details
