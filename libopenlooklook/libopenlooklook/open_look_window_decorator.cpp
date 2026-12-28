// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenlooklook/private/open_look_window_decorator.hpp>

#include <libopenlooklook/private/open_look_colors.hpp>
#include <libopenlooklook/private/open_look_control_look.hpp>
#include <libopenlooklook/private/open_look_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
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

// All sizes and colors: docs/open-look-look.md, "Window frame".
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
    : ngui::look::WindowDecorator(text) {}

bool OpenLookWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool OpenLookWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool OpenLookWindowDecorator::is_shown(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return !is_small(window_look()) && is_minimizable();
    case Region::zoom_button:
      return !is_small(window_look()) && is_zoomable();
    default:
      return false;
  }
}

float OpenLookWindowDecorator::bar_width() const {
  const auto shown = std::ranges::count_if(
      buttons, [this](Region button) { return is_shown(button); });
  return std::max(content_size().w, static_cast<float>(shown) * cell_width);
}

gfx::Rect OpenLookWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar()
                        ? frame_width + caption_height_of(window_look())
                        : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect OpenLookWindowDecorator::bounds() const {
  // these windows have no shadow
  return frame_rect();
}

std::vector<gfx::Rect> OpenLookWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {std::max(0.0F, content_size().w), 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect OpenLookWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // the frame above it resizes the window
  return {0, -caption_height_of(window_look()), bar_width(), 0};
}

gfx::Rect OpenLookWindowDecorator::button_rect(Region button) const {
  if (!is_shown(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = title_bar_rect();
  if (button == Region::zoom_button) {
    return {bar.x1 - cell_width, bar.y0, bar.x1, bar.y1 - edge_width};
  }
  const float left =
      button == Region::close_button && is_shown(Region::minimize_button)
          ? bar.x0 + cell_width
          : bar.x0;
  return {left, bar.y0, left + cell_width, bar.y1 - edge_width};
}

gfx::Rect OpenLookWindowDecorator::caption_rect() const {
  gfx::Rect area = title_bar_rect();
  area.y1 -= edge_width;
  for (const Region button : buttons) {
    if (!is_shown(button)) {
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

gfx::Rect OpenLookWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
OpenLookWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each,
  // longer than one sees them, so that they are easy to hit
  constexpr float reach = 2 * corner_length;
  const gfx::Rect frame = frame_rect();
  const float corner = std::max(
      frame_width, std::min({reach, frame.width() / 2, frame.height() / 2}));
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  const float top = frame.y0 + frame_width;
  const float bottom = frame.y1 - frame_width;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {frame.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {right, from_y, frame.x1, to_y}, .region = Region::right_border},
      {.rect = {from_x, frame.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, frame.y1},
       .region = Region::bottom_border},
      {.rect = {frame.x0, frame.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {frame.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, frame.y0, frame.x1, top},
       .region = Region::right_top_corner},
      {.rect = {right, top, frame.x1, from_y},
       .region = Region::right_top_corner},
      {.rect = {frame.x0, bottom, from_x, frame.y1},
       .region = Region::left_bottom_corner},
      {.rect = {frame.x0, to_y, left, bottom},
       .region = Region::left_bottom_corner},
      {.rect = {to_x, bottom, right, frame.y1},
       .region = Region::right_bottom_corner},
      {.rect = {right, to_y, frame.x1, bottom},
       .region = Region::right_bottom_corner}};
}

Region OpenLookWindowDecorator::region_at(gfx::Point where) const {
  if (!has_border()) {
    return Region::none;
  }
  for (const Region button : buttons) {
    if (button_rect(button).contains(where)) {
      return button;
    }
  }
  if (resize_rect().contains(where)) {
    return Region::right_bottom_corner;
  }
  // the window's other edges are in resize_areas()
  return title_bar_rect().contains(where) ? Region::title_bar : Region::none;
}

void OpenLookWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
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
  const std::string shown =
      system.string_width(title(), role) <= room
          ? title()
          : system.truncate(title(), room, text::TruncationMode::end, role);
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
