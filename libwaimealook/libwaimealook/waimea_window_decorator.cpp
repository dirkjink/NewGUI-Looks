// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwaimealook/private/waimea_window_decorator.hpp>

#include <libwaimealook/private/waimea_colors.hpp>
#include <libwaimealook/private/waimea_control_look.hpp>
#include <libwaimealook/private/waimea_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace waimealook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/waimea-look.md, "Window frame".
// A line goes around the window and between its parts: the title bar, the
// content, and the edge below it
constexpr float title_height = 19;
constexpr float edge_height = 5;

// The grips at the ends of the edge, with the line after each
constexpr float grip_width = 26;

// The buttons: a square each, with nothing but its sign
constexpr float button_size = 15;
constexpr float least_title = 20;
// from the button at the left to the title, and from that to the next button
constexpr float title_left = 4;
constexpr float title_right = 6;

// The buttons from the left end of the title bar on, and from the right one
constexpr std::array buttons{Region::minimize_button, Region::zoom_button,
                             Region::close_button};

// The signs of the buttons, as measured
constexpr auto close_rows = std::to_array<std::string_view>(
    {"#.......#", ".#.....#.", "..#...#..", "...#.#...", "....#....",
     "...#.#...", "..#...#..", ".#.....#.", "#.......#"});
constexpr auto minimize_rows = std::to_array<std::string_view>(
    {".........", "#########", "#.......#", "#########", ".........",
     ".........", ".........", ".........", "........."});
constexpr auto zoom_rows = std::to_array<std::string_view>(
    {"#########", "#########", "#.......#", "#.......#", "#.......#",
     "#.......#", "#.......#", "#.......#", "#########"});
constexpr float sign_size = 9;

std::span<const std::string_view> sign_of(Region button) {
  switch (button) {
    case Region::minimize_button:
      return minimize_rows;
    case Region::zoom_button:
      return zoom_rows;
    default:
      return close_rows;
  }
}

}  // namespace

WaimeaWindowDecorator::WaimeaWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool WaimeaWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool WaimeaWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool WaimeaWindowDecorator::is_enabled(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return is_minimizable();
    case Region::zoom_button:
      return is_zoomable() && is_resizable();
    default:
      return false;
  }
}

float WaimeaWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
  return std::max(content_size().w, (count * button_size) + least_title);
}

gfx::Rect WaimeaWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_height : line_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-line_width, -top, width + line_width, size.h + edge_height};
}

gfx::Rect WaimeaWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> WaimeaWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {content_size().w, 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect WaimeaWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  return {0, line_width - title_height, bar_width(), -line_width};
}

gfx::Rect WaimeaWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  constexpr float top = line_width + 1 - title_height;
  float left = line_width;
  if (button != Region::minimize_button) {
    // from the right end on: that which closes, and that which maximizes
    left = bar_width() - line_width - button_size;
    if (button == Region::zoom_button && is_enabled(Region::close_button)) {
      left -= button_size;
    }
  }
  return {left, top, left + button_size, top + button_size};
}

gfx::Rect WaimeaWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the right grip; the left one is in resize_areas()
  const gfx::Rect frame = frame_rect();
  const float width = std::min(grip_width + line_width, frame.width() / 2);
  return {frame.x1 - width, frame.y1 - edge_height, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
WaimeaWindowDecorator::resize_areas() const {
  const gfx::Rect right = resize_rect();
  if (!has_area(right)) {
    return {};
  }
  const float left = frame_rect().x0;
  return {{.rect = right, .region = Region::right_bottom_corner},
          {.rect = {left, right.y0, left + right.width(), right.y1},
           .region = Region::left_bottom_corner}};
}

Region WaimeaWindowDecorator::region_at(gfx::Point where) const {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.contains(where)) {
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
  // the lines at the sides and the middle of the edge below do nothing
  if (where.y >= 0) {
    return Region::none;
  }
  return has_title_bar() ? Region::title_bar : Region::top_border;
}

void WaimeaWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void WaimeaWindowDecorator::draw(DrawContext& context) {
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
  draw_edge(context);
  if (has_title_bar()) {
    draw_title_bar(context);
  }
  canvas.restore();
}

void WaimeaWindowDecorator::draw_edge(DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect frame = frame_rect();
  // what is left of it are the lines
  fill(canvas, frame, theme_of(context.palette).line);
  const gfx::Color desktop = behind(context.palette.get(ColorRole::window_tab));
  const auto draw_part = [&](const gfx::Rect& part, Face face) {
    if (!is_focus()) {
      face.from = mix(face.from, desktop, edge_see_through);
      face.to = mix(face.to, desktop, edge_see_through);
    }
    draw_face(canvas, part, face);
  };
  const gfx::Rect edge{frame.x0 + line_width,
                       frame.y1 - edge_height + line_width,
                       frame.x1 - line_width, frame.y1 - line_width};
  const float grip =
      std::min(grip_width - line_width, (edge.width() - line_width) / 2);
  // without the focus both begin a little darker
  Face middle = edge_face(green);
  Face side = grip_face();
  if (!is_focus()) {
    middle.from = hex(0x708078);
    side.from = hex(0xDFD080);
  }
  draw_part({edge.x0, edge.y0, edge.x0 + grip, edge.y1}, side);
  draw_part({edge.x1 - grip, edge.y0, edge.x1, edge.y1}, side);
  draw_part({edge.x0 + grip_width, edge.y0, edge.x1 - grip_width, edge.y1},
            middle);
}

void WaimeaWindowDecorator::draw_title_bar(DrawContext& context) const {
  const gfx::Rect bar = title_bar_rect();
  draw_face(context.canvas, bar,
            title_face(theme_of(context.palette),
                       context.palette.get(ColorRole::window_tab), is_focus()));
  gfx::Rect room{bar.x0 + title_left, bar.y0, bar.x1 - title_right, bar.y1};
  for (const Region button : buttons) {
    draw_button(context, button);
    const gfx::Rect area = button_rect(button);
    if (!has_area(area)) {
      continue;
    }
    if (button == Region::minimize_button) {
      room.x0 = area.x1 + title_left;
    } else {
      room.x1 = std::min(room.x1, area.x0 - title_right);
    }
  }
  draw_title(context, room);
}

void WaimeaWindowDecorator::draw_button(DrawContext& context,
                                        Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  // only the sign says that it is pressed
  draw_pattern(
      context.canvas, box_in(area, {sign_size, sign_size}), sign_of(button),
      '#', is_pressed(button) ? hex(0x506058) : theme_of(context.palette).ink);
}

void WaimeaWindowDecorator::draw_title(DrawContext& context,
                                       const gfx::Rect& area) const {
  if (!has_area(area) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const float most = area.width();
  const std::string shown =
      system.string_width(title(), role) <= most
          ? title()
          : system.truncate(title(), most, text::TruncationMode::end, role);
  // at the right end
  const float left =
      std::floor(std::max(area.x0, area.x1 - system.string_width(shown, role)));
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  const text::ShapedText run = system.shape(shown, role);
  const gfx::Point place{left, std::round(baseline)};
  const gfx::Color ink = context.palette.get(
      is_focus() ? ColorRole::window_text : ColorRole::window_inactive_text);
  if (is_focus()) {
    // a shadow, one pixel to the right and down
    run.draw(canvas, {place.x + 1, place.y + 1},
             {.color = is_light(ink) ? hex(0x000000) : hex(0xFFFFFF)});
  }
  run.draw(canvas, place, {.color = ink});
  canvas.restore();
}

}  // namespace waimealook::details
