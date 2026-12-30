// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmistlook/private/mist_window_decorator.hpp>

#include <libmistlook/private/mist_colors.hpp>
#include <libmistlook/private/mist_control_look.hpp>
#include <libmistlook/private/mist_drawing.hpp>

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

namespace mistlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/mist-look.md, "Window frame".
// The frame around the window: a black line above and at the sides, the title
// between two such lines, and below the content a bar between two more
constexpr float side_width = 1;
constexpr float bottom_height = 5;
constexpr float title_bar_height = 19;

// The title: from the left edge of the frame, and its distance from the buttons
constexpr float title_left = 5;
constexpr float title_gap = 2;

// The buttons, as high as the title, this far from the edges of the frame and
// from each other
constexpr gfx::Size button_size{17, 17};
constexpr float button_top = 1;
constexpr float button_inset = 2;
constexpr float button_gap = 2;
constexpr float button_step = button_size.w + button_gap;

// The buttons, from the right end on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = 20;

float corner_length_of(const gfx::Rect& frame) {
  return std::max(bottom_height, std::min({corner_length, frame.width() / 2,
                                           frame.height() / 2}));
}

// The signs of the buttons, as measured
constexpr auto close_sign = std::to_array<std::string_view>(
    {"##.....##", "###...###", ".###.###.", "..#####..", "...###...",
     "..#####..", ".###.###.", "###...###", "##.....##"});
constexpr auto zoom_sign = std::to_array<std::string_view>(
    {"#########", "#########", "#.......#", "#.......#", "#.......#",
     "#.......#", "#.......#", "#.......#", "#########"});
constexpr auto minimize_sign = std::to_array<std::string_view>(
    {".........", ".........", ".........", ".........", ".........",
     ".........", ".........", "#########", "#########"});

std::span<const std::string_view> sign_of(Region button) {
  switch (button) {
    case Region::zoom_button:
      return zoom_sign;
    case Region::minimize_button:
      return minimize_sign;
    default:
      return close_sign;
  }
}

}  // namespace

MistWindowDecorator::MistWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool MistWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool MistWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool MistWindowDecorator::is_enabled(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return is_minimizable();
    case Region::zoom_button:
      return is_zoomable();
    default:
      return false;
  }
}

int MistWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float MistWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, count * button_step);
}

gfx::Rect MistWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : side_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-side_width, -top, width + side_width, size.h + bottom_height};
}

gfx::Rect MistWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> MistWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {frame.x1 - side_width, 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect MistWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  constexpr float resize_top = 3;
  return {0, resize_top - title_bar_height, bar_width(), 0};
}

gfx::Rect MistWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the ones the window does without
  int place = 0;
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    place += is_enabled(other) ? 1 : 0;
  }
  const gfx::Rect frame = frame_rect();
  const float right =
      frame.x1 - button_inset - (static_cast<float>(place) * button_step);
  const float top = frame.y0 + button_top;
  return {right - button_size.w, top, right, top + button_size.h};
}

gfx::Rect MistWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - side_width, frame.y1 - bottom_height, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
MistWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float corner = corner_length_of(frame);
  const float left = frame.x0 + side_width;
  const float right = frame.x1 - side_width;
  const float top =
      has_title_bar() ? title_bar_rect().y0 : frame.y0 + side_width;
  // the buttons reach nearer to the upper edge than the rest of the bar
  const float buttons_left = button_count() > 0 ? title_end() : frame.x1;
  const float above = std::min(top, frame.y0 + button_top);
  const float bottom = frame.y1 - bottom_height;
  // the corners are at least as long as the bar below is high, which can be
  // more than half of a frame without buttons
  const float corner_x = std::min(corner, frame.width() / 2);
  const float from_x = frame.x0 + corner_x;
  const float to_x = frame.x1 - corner_x;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {frame.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {right, from_y, frame.x1, to_y}, .region = Region::right_border},
      {.rect = {from_x, frame.y0, std::min(to_x, buttons_left), top},
       .region = Region::top_border},
      {.rect = {std::min(to_x, buttons_left), frame.y0, to_x, above},
       .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, frame.y1},
       .region = Region::bottom_border},
      {.rect = {frame.x0, frame.y0, std::min(from_x, buttons_left), top},
       .region = Region::left_top_corner},
      {.rect = {frame.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, frame.y0, frame.x1, button_count() > 0 ? above : top},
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

Region MistWindowDecorator::region_at(gfx::Point where) const {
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

void MistWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void MistWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  const Theme theme = theme_of(context.palette);
  const gfx::Color line =
      context.palette.get(is_focus() ? ColorRole::window_border
                                     : ColorRole::window_inactive_border);
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  fill(canvas, frame, theme.paper);
  gfx::Rect inside = frame;
  draw_lines(canvas, inside, line);
  if (is_focus()) {
    // the lines beside the content
    const float bottom = frame.y1 - bottom_height;
    fill(canvas, {frame.x0, bottom, frame.x1, bottom + line_width}, line);
    if (has_title_bar()) {
      fill(canvas, {frame.x0, -line_width, frame.x1, 0}, line);
    }
  }
  if (has_title_bar()) {
    draw_title_box(context);
    for (const Region button : buttons) {
      draw_button(context, button);
    }
    draw_title(context);
  }
  canvas.restore();
}

gfx::Rect MistWindowDecorator::title_box() const {
  return {0, line_width - title_bar_height, bar_width(), -line_width};
}

void MistWindowDecorator::draw_title_box(DrawContext& context) const {
  const gfx::Rect box = title_box();
  // without the focus it has the color of windows and no edges
  if (!is_focus() || !has_area(box)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, box, context.palette.get(ColorRole::window_tab));
  constexpr float part = 0.2F;
  const gfx::Color light = hex(0xFFFFFF, part);
  const gfx::Color dark = hex(0x000000, part);
  // each edge goes over the whole side, so that the corners have two
  fill(canvas, {box.x0, box.y0, box.x1, box.y0 + line_width}, light);
  fill(canvas, {box.x0, box.y0, box.x0 + line_width, box.y1}, light);
  fill(canvas, {box.x0, box.y1 - line_width, box.x1, box.y1}, dark);
  fill(canvas, {box.x1 - line_width, box.y0, box.x1, box.y1}, dark);
}

float MistWindowDecorator::title_end() const {
  const gfx::Rect frame = frame_rect();
  float end = frame.x1 - title_left;
  for (const Region region : buttons) {
    if (const gfx::Rect button = button_rect(region); has_area(button)) {
      end = std::min(end, button.x0 - title_gap);
    }
  }
  return end;
}

void MistWindowDecorator::draw_button(DrawContext& context,
                                      Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const bool pressed = is_pressed(button);
  if (hover() == button && !pressed) {
    constexpr float veil = 0.3F;
    fill(canvas, area, hex(0xFFFFFF, veil));
  }
  const std::span<const std::string_view> sign = sign_of(button);
  const auto width = static_cast<float>(sign.front().size());
  draw_pattern(canvas, box_in(area, {width, width}), sign, '#',
               is_focus() && !pressed
                   ? context.palette.get(ColorRole::window_text)
                   : theme_of(context.palette).gray);
}

void MistWindowDecorator::draw_title(DrawContext& context) const {
  const gfx::Rect box = title_box();
  const gfx::Rect area{frame_rect().x0 + title_left, box.y0, title_end(),
                       box.y1};
  if (!has_area(area) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const std::string shown =
      system.string_width(title(), role) <= area.width()
          ? title()
          : system.truncate(title(), area.width(), text::TruncationMode::end,
                            role);
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {area.x0, std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace mistlook::details
